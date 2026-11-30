#include "TextureManager.h"
#include "base/DirectXCommon.h"
#include "utility/StringUtility.h"
#include <cassert>

TextureManager* TextureManager::GetInstance()
{
	static TextureManager instance;
	return &instance;
}

void TextureManager::Initialize(DirectXCommon* dxCommon)
{
	assert(dxCommon);
	dxCommon_ = dxCommon;
	textureDatas_.reserve(kMaxTextureCount); // 要素数の上限を確保しておく
}

void TextureManager::Finalize()
{
	textureDatas_.clear();
	intermediateResources_.clear();
	dxCommon_ = nullptr;
}

uint32_t TextureManager::LoadTexture(const std::string& filePath)
{
	assert(dxCommon_);

	// すでに読み込み済みなら、その番号を返す（二重読み込み防止）
	for (uint32_t i = 0; i < textureDatas_.size(); ++i) {
		if (textureDatas_[i].filePath == filePath) {
			return i;
		}
	}

	// 上限チェック
	assert(textureDatas_.size() < kMaxTextureCount);

	// ファイル読み込み
	DirectX::ScratchImage image{};
	std::wstring filePathW = StringUtility::ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_NONE, nullptr, image);
	assert(SUCCEEDED(hr));

	// ミップマップ生成
	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(),
		DirectX::TEX_FILTER_DEFAULT, 0, mipImages);
	assert(SUCCEEDED(hr));

	// テクスチャデータを追加
	textureDatas_.emplace_back();
	TextureData& textureData = textureDatas_.back();
	uint32_t textureIndex = static_cast<uint32_t>(textureDatas_.size() - 1);

	textureData.filePath = filePath;
	textureData.metadata = mipImages.GetMetadata();
	textureData.resource = dxCommon_->CreateTextureResource(textureData.metadata);
	textureData.srvIndex = kSRVIndexStart + textureIndex;

	// 転送コマンドを積む（中間リソースは転送完了まで保持）
	intermediateResources_.push_back(dxCommon_->UploadTextureData(textureData.resource.Get(), mipImages));

	// SRV作成
	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = textureData.metadata.format;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srvDesc.Texture2D.MipLevels = static_cast<UINT>(textureData.metadata.mipLevels);

	dxCommon_->GetDevice()->CreateShaderResourceView(
		textureData.resource.Get(), &srvDesc,
		DirectXCommon::GetCPUDescriptorHandle(dxCommon_->GetSrvDescriptorHeap(), dxCommon_->GetDescriptorSizeSRV(), textureData.srvIndex));

	return textureIndex;
}

void TextureManager::ReleaseIntermediateResources()
{
	intermediateResources_.clear();
}

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandleGPU(uint32_t textureIndex) const
{
	assert(textureIndex < textureDatas_.size());
	return DirectXCommon::GetGPUDescriptorHandle(
		dxCommon_->GetSrvDescriptorHeap(), dxCommon_->GetDescriptorSizeSRV(), textureDatas_[textureIndex].srvIndex);
}

const DirectX::TexMetadata& TextureManager::GetMetaData(uint32_t textureIndex) const
{
	assert(textureIndex < textureDatas_.size());
	return textureDatas_[textureIndex].metadata;
}
