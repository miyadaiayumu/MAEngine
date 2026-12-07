#include "Sprite.h"
#include "SpriteCommon.h"
#include "base/DirectXCommon.h"
#include "base/TextureManager.h"
#include "math/Matrix4x4.h"
#include "math/Vector3.h"
#include <cassert>
#include <cstring>
#include <utility>

// main.cpp の Material / TransformationMatrix と名前が衝突しないよう Sprite 専用の型にする
// （並びは main.cpp の Material / Object3d.PS.hlsl と同じ）
struct Sprite::SpriteMaterial {
	float color[4];
	int32_t enableLighting;
	int32_t lightingType;
	float padding[2];
	Matrix4x4 uvTransform;
};

struct Sprite::SpriteTransformationMatrix {
	Matrix4x4 WVP;
	Matrix4x4 World;
};

void Sprite::Initialize(SpriteCommon* spriteCommon, const std::string& textureFilePath)
{
	assert(spriteCommon);
	spriteCommon_ = spriteCommon;
	DirectXCommon* dxCommon = spriteCommon_->GetDxCommon();

	// テクスチャは TextureManager に任せる（読み込み済みなら再利用される）
	textureIndex_ = TextureManager::GetInstance()->LoadTexture(textureFilePath);

	// ---- 頂点バッファ（4頂点）----
	vertexResource_ = dxCommon->CreateBufferResource(sizeof(SpriteVertex) * 4);
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
	vertexBufferView_.SizeInBytes = sizeof(SpriteVertex) * 4;
	vertexBufferView_.StrideInBytes = sizeof(SpriteVertex);
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));

	// ---- インデックスバッファ（6個）----
	indexResource_ = dxCommon->CreateBufferResource(sizeof(uint32_t) * 6);
	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
	indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;
	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
	// 0:左下 1:左上 2:右下 3:右上
	indexData_[0] = 0; indexData_[1] = 1; indexData_[2] = 2;
	indexData_[3] = 1; indexData_[4] = 3; indexData_[5] = 2;

	// ---- マテリアル ----
	materialResource_ = dxCommon->CreateBufferResource((sizeof(SpriteMaterial) + 0xff) & ~0xff);
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	materialData_->color[0] = materialData_->color[1] = materialData_->color[2] = materialData_->color[3] = 1.0f;
	materialData_->enableLighting = 0; // スプライトはライティングなし
	materialData_->lightingType = 0;
	materialData_->padding[0] = materialData_->padding[1] = 0.0f;
	materialData_->uvTransform = Matrix4x4::MakeIdentity4x4();

	// ---- 座標変換行列 ----
	transformationMatrixResource_ = dxCommon->CreateBufferResource((sizeof(SpriteTransformationMatrix) + 0xff) & ~0xff);
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
	transformationMatrixData_->WVP = Matrix4x4::MakeIdentity4x4();
	transformationMatrixData_->World = Matrix4x4::MakeIdentity4x4();

	// 初期状態: サイズ・切り取り範囲を画像サイズに合わせる
	AdjustTextureSize();
	size_[0] = textureSize_[0];
	size_[1] = textureSize_[1];

	Update();
}

void Sprite::AdjustTextureSize()
{
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);
	textureLeftTop_[0] = 0.0f;
	textureLeftTop_[1] = 0.0f;
	textureSize_[0] = static_cast<float>(metadata.width);
	textureSize_[1] = static_cast<float>(metadata.height);
}

void Sprite::SetTexture(const std::string& textureFilePath)
{
	textureIndex_ = TextureManager::GetInstance()->LoadTexture(textureFilePath);
	AdjustTextureSize();
	isVertexDirty_ = true; // 別テクスチャになるので UV を作り直す
}

void Sprite::SetColor(float r, float g, float b, float a)
{
	materialData_->color[0] = r;
	materialData_->color[1] = g;
	materialData_->color[2] = b;
	materialData_->color[3] = a;
}

const float* Sprite::GetColor() const
{
	return materialData_->color;
}

void Sprite::Update()
{
	// 頂点（位置・UV）は、アンカー・反転・切り取り・テクスチャが変わったときだけ書き換える
	// （移動・拡縮・回転は行列側で行うので、頂点の書き換えは不要）
	if (isVertexDirty_) {
		// ---- 頂点位置（アンカーポイントを基準にした 0〜1 の単位矩形。大きさは行列の scale で与える）----
		float left = 0.0f - anchor_[0];
		float right = 1.0f - anchor_[0];
		float top = 0.0f - anchor_[1];
		float bottom = 1.0f - anchor_[1];
		if (isFlipX_) { std::swap(left, right); }
		if (isFlipY_) { std::swap(top, bottom); }

		// ---- UV（ピクセル指定の切り取り範囲 → 0〜1 に変換）----
		const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);
		const float texW = static_cast<float>(metadata.width);
		const float texH = static_cast<float>(metadata.height);
		const float texLeft = textureLeftTop_[0] / texW;
		const float texRight = (textureLeftTop_[0] + textureSize_[0]) / texW;
		const float texTop = textureLeftTop_[1] / texH;
		const float texBottom = (textureLeftTop_[1] + textureSize_[1]) / texH;

		// 左下
		vertexData_[0] = { { left, bottom }, { texLeft, texBottom }, { 0.0f, 0.0f, -1.0f } };
		// 左上
		vertexData_[1] = { { left, top }, { texLeft, texTop }, { 0.0f, 0.0f, -1.0f } };
		// 右下
		vertexData_[2] = { { right, bottom }, { texRight, texBottom }, { 0.0f, 0.0f, -1.0f } };
		// 右上
		vertexData_[3] = { { right, top }, { texRight, texTop }, { 0.0f, 0.0f, -1.0f } };

		isVertexDirty_ = false;
	}

	// ---- 座標変換行列 ----
	Matrix4x4 world = Matrix4x4::MakeAffineMatrix(
		Vector3(size_[0], size_[1], 1.0f),
		Vector3(0.0f, 0.0f, rotation_),
		Vector3(position_[0], position_[1], 0.0f));
	// view * 正射影は全スプライト共通なので SpriteCommon が保持するものを使う
	transformationMatrixData_->WVP = Matrix4x4::Multiply(world, spriteCommon_->GetViewProjectionMatrix());
	transformationMatrixData_->World = world;
}

void Sprite::Draw()
{
	ID3D12GraphicsCommandList* commandList = spriteCommon_->GetDxCommon()->GetCommandList();

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
	commandList->IASetIndexBuffer(&indexBufferView_);

	commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());
	commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(textureIndex_));

	commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}
