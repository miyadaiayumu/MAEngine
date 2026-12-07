#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>

class SpriteCommon;

// 1枚のスプライト（2D画像）
// ・座標、サイズ、回転、色をスプライトごとに指定できる
// ・テクスチャは TextureManager が一括管理（同じ画像なら読み込みは1回だけ）
// ・テクスチャの一部だけを切り取って表示できる（SetTextureLeftTop / SetTextureSize）
class Sprite {
public:
	// 2D用の頂点データ（位置は x,y のみ。main.cpp 側の型と衝突しないよう float で持つ）
	struct SpriteVertex {
		float position[2];
		float texcoord[2];
		float normal[3]; // Object3d.VS の入力に合わせて保持（スプライトでは未使用）
	};

	// textureFilePath のテクスチャで初期化（座標 0,0 / サイズ=画像サイズ / 切り取り=画像全体）
	void Initialize(SpriteCommon* spriteCommon, const std::string& textureFilePath);

	// 毎フレーム呼ぶ（頂点・UV・行列の更新）
	void Update();
	// 描画（事前に SpriteCommon::CommonDrawSetting() を呼んでおくこと）
	void Draw();

	// ---- 座標・サイズ・回転・色（スプライトごとに指定）----
	void SetPosition(float x, float y) { position_[0] = x; position_[1] = y; }
	void SetSize(float w, float h) { size_[0] = w; size_[1] = h; }
	void SetRotation(float radian) { rotation_ = radian; }
	void SetColor(float r, float g, float b, float a);
	// 画像のどこを基準点にするか（0,0=左上 / 0.5,0.5=中心 / 1,1=右下）
	// ※ 頂点に影響する項目（アンカー・反転・切り取り）は、値が変わったときだけ頂点バッファを更新する
	void SetAnchorPoint(float x, float y) {
		if (anchor_[0] == x && anchor_[1] == y) { return; }
		anchor_[0] = x; anchor_[1] = y;
		isVertexDirty_ = true;
	}
	void SetFlipX(bool flip) {
		if (isFlipX_ == flip) { return; }
		isFlipX_ = flip;
		isVertexDirty_ = true;
	}
	void SetFlipY(bool flip) {
		if (isFlipY_ == flip) { return; }
		isFlipY_ = flip;
		isVertexDirty_ = true;
	}

	// ---- テクスチャの切り取り範囲（ピクセル単位）----
	void SetTextureLeftTop(float x, float y) {
		if (textureLeftTop_[0] == x && textureLeftTop_[1] == y) { return; }
		textureLeftTop_[0] = x; textureLeftTop_[1] = y;
		isVertexDirty_ = true;
	}
	void SetTextureSize(float w, float h) {
		if (textureSize_[0] == w && textureSize_[1] == h) { return; }
		textureSize_[0] = w; textureSize_[1] = h;
		isVertexDirty_ = true;
	}

	// テクスチャを差し替える（画像は TextureManager が管理）
	void SetTexture(const std::string& textureFilePath);

	// ---- getter（外部から値を参照できる）----
	const float* GetPosition() const { return position_; }
	const float* GetSize() const { return size_; }
	float GetRotation() const { return rotation_; }
	const float* GetColor() const;
	const float* GetAnchorPoint() const { return anchor_; }
	bool GetFlipX() const { return isFlipX_; }
	bool GetFlipY() const { return isFlipY_; }
	const float* GetTextureLeftTop() const { return textureLeftTop_; }
	const float* GetTextureSize() const { return textureSize_; }
	uint32_t GetTextureIndex() const { return textureIndex_; }

private:
	// テクスチャ全体のサイズ・切り取り範囲を画像サイズに合わせる
	void AdjustTextureSize();

private:
	SpriteCommon* spriteCommon_ = nullptr;

	// 頂点
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	SpriteVertex* vertexData_ = nullptr;
	uint32_t* indexData_ = nullptr;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	// マテリアル（色・UV行列）
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	struct SpriteMaterial; // 実体は Sprite.cpp
	SpriteMaterial* materialData_ = nullptr;

	// 座標変換行列
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	struct SpriteTransformationMatrix; // 実体は Sprite.cpp
	SpriteTransformationMatrix* transformationMatrixData_ = nullptr;

	// スプライトごとのパラメータ
	float position_[2] = { 0.0f, 0.0f };
	float size_[2] = { 100.0f, 100.0f };
	float rotation_ = 0.0f;
	float anchor_[2] = { 0.0f, 0.0f };
	bool isFlipX_ = false;
	bool isFlipY_ = false;

	// 頂点（位置・UV）の再書き込みが必要か。移動・拡縮・回転は行列側で行うので対象外
	bool isVertexDirty_ = true;

	// テクスチャ
	uint32_t textureIndex_ = 0;
	float textureLeftTop_[2] = { 0.0f, 0.0f };
	float textureSize_[2] = { 100.0f, 100.0f };
};
