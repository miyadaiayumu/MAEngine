#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>
#include <vector>
#include "externals/DirectXTex/DirectXTex.h"

class DirectXCommon;

// テクスチャを一括管理するシングルトン
// ・同じファイルパスは1回しか読み込まない（Sprite 1枚ごとに画像を読まない）
// ・SRVヒープの空きインデックスにSRVを作り、そのインデックスを返す
class TextureManager {
public:
	// SRVヒープ内でテクスチャ用に使い始める番号
	// （0=ImGui, 1〜20付近=main.cpp 内の既存テクスチャ/Instancing が使用済みのため、余裕を持たせて 32 から）
	static constexpr uint32_t kSRVIndexStart = 32;
	// 管理できるテクスチャの最大数（SRVヒープ 128 - 開始位置）
	static constexpr uint32_t kMaxTextureCount = 128 - kSRVIndexStart;

	static TextureManager* GetInstance();

	void Initialize(DirectXCommon* dxCommon);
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
		uint32_t srvIndex = 0;
	};

	DirectXCommon* dxCommon_ = nullptr;
	std::vector<TextureData> textureDatas_;
	// UploadTextureData の中間リソース（転送完了まで保持）
	std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> intermediateResources_;
};
