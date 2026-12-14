#pragma once
#include <d3d12.h>
#include <cstdint>
#include <vector>

class DirectXCommon;

// SRVヒープの番号を一括で管理するクラス
// ・ImGui と TextureManager が同じ窓口から番号を受け取ることで、SRVヒープを共有する
class SrvManager {
public:
	// SRVヒープの総数（DirectXCommon で作っているヒープ数と合わせる）
	static constexpr uint32_t kMaxSRVCount = 128;

	void Initialize(DirectXCommon* dxCommon);

	// 空き番号を1つ払い出す
	uint32_t Allocate();
	// 使い終わった番号を返す（再利用される）
	void Free(uint32_t index);
	// CPUハンドルから番号を逆算する（ImGui のコールバック用）
	uint32_t GetIndexFromCPUHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) const;
	// 番号を count 番まで使用済みにする
	// （main.cpp が直書きしている番号を守るために使う。後から Allocate に置き換えれば不要）
	void Reserve(uint32_t count);

	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(uint32_t index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(uint32_t index) const;

	// テクスチャ(Texture2D)用のSRVを作成する
	void CreateSRVForTexture2D(uint32_t index, ID3D12Resource* resource, DXGI_FORMAT format, UINT mipLevels);

private:
	DirectXCommon* dxCommon_ = nullptr;
	// 次に払い出す番号
	uint32_t useIndex_ = 0;
	// Free された番号（次の Allocate で再利用する）
	std::vector<uint32_t> freeList_;
};
