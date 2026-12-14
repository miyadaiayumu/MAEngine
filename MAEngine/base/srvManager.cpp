#include "srvManager.h"
#include "base/DirectXCommon.h"
#include <cassert>

void SrvManager::Initialize(DirectXCommon* dxCommon)
{
	assert(dxCommon);
	dxCommon_ = dxCommon;
	useIndex_ = 0;
	freeList_.clear();
}

uint32_t SrvManager::Allocate()
{
	// 返却された番号があれば再利用する
	if (!freeList_.empty()) {
		uint32_t index = freeList_.back();
		freeList_.pop_back();
		return index;
	}
	// ヒープが満杯
	assert(useIndex_ < kMaxSRVCount);
	return useIndex_++;
}

void SrvManager::Free(uint32_t index)
{
	assert(index < useIndex_);
	freeList_.push_back(index);
}

uint32_t SrvManager::GetIndexFromCPUHandle(D3D12_CPU_DESCRIPTOR_HANDLE handle) const
{
	D3D12_CPU_DESCRIPTOR_HANDLE start = dxCommon_->GetSrvDescriptorHeap()->GetCPUDescriptorHandleForHeapStart();
	return static_cast<uint32_t>((handle.ptr - start.ptr) / dxCommon_->GetDescriptorSizeSRV());
}

void SrvManager::Reserve(uint32_t count)
{
	assert(count >= useIndex_ && count <= kMaxSRVCount);
	useIndex_ = count;
}

D3D12_CPU_DESCRIPTOR_HANDLE SrvManager::GetCPUDescriptorHandle(uint32_t index) const
{
	return DirectXCommon::GetCPUDescriptorHandle(
		dxCommon_->GetSrvDescriptorHeap(), dxCommon_->GetDescriptorSizeSRV(), index);
}

D3D12_GPU_DESCRIPTOR_HANDLE SrvManager::GetGPUDescriptorHandle(uint32_t index) const
{
	return DirectXCommon::GetGPUDescriptorHandle(
		dxCommon_->GetSrvDescriptorHeap(), dxCommon_->GetDescriptorSizeSRV(), index);
}

void SrvManager::CreateSRVForTexture2D(uint32_t index, ID3D12Resource* resource, DXGI_FORMAT format, UINT mipLevels)
{
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = mipLevels;

	dxCommon_->GetDevice()->CreateShaderResourceView(resource, &srvDesc, GetCPUDescriptorHandle(index));
}
