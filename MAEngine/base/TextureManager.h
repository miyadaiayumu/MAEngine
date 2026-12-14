#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>
#include <vector>
#include "externals/DirectXTex/DirectXTex.h"

class DirectXCommon;
class SrvManager;

// テクスチャを一括管理するシングルトン
// ・同じファイルパスは1回しか読み込まない（Sprite 1枚ごとに画像を読まない）
// ・SRVの番号は SrvManager から払い出してもらう（ImGui と同じ窓口でSRVヒープを共有）
class TextureManager {
public:
	// 管理できるテクスチャの最大数（SRVヒープ 128 - ImGui(1) - main.cpp直書き(16) 分に余裕を持たせる）
	static constexpr uint32_t kMaxTextureCount = 96;

	static TextureManager* GetInstance();

	void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);
	void Finalize();

	// テクスチャを読み込み、テクスチャ番号(textureIndex)を返す。読み込み済みなら既存の番号を返す
	uint32_t LoadTexture(const std::string& filePath);

	// 最初の PostDraw の後（GPUへの転送完了後）に呼んで中間リソースを解放する
	void ReleaseIntermediateResources();

	// SRVの GPU ハンドル（描画時に SetGraphicsRootDescriptorTable へ渡す）
	D3D12_GPU_DESCRIPTOR_HANDLE GetSrvHandleGPU(uint32_t textureIndex) const;
	// 画像のメタデータ（幅・高さなど。切り取り範囲の計算に使う）
	const DirectX::TexMetadata& GetMetaData(uint32_t textureIndex) const;

private:
	TextureManager() = default;
	~TextureManager() = default;
	TextureManager(const TextureManager&) = delete;
	TextureManager& operator=(const TextureManager&) = delete;

	struct TextureData {
		std::string filePath;
		DirectX::TexMetadata metadata;
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		uint32_t srvIndex = 0; // SrvManager から払い出された番号
	};

	DirectXCommon* dxCommon_ = nullptr;
	SrvManager* srvManager_ = nullptr;
	std::vector<TextureData> textureDatas_;
	// UploadTextureData の中間リソース（転送完了まで保持）
	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> intermediateResources_;
};
