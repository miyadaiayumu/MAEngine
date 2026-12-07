#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "math/Matrix4x4.h"

class DirectXCommon;

// スプライト共通部：RootSignature / PSO の生成と、描画前の共通設定を担当する
class SpriteCommon {
public:
	void Initialize(DirectXCommon* dxCommon);

	// 全スプライト描画の前に1回呼ぶ（RootSignature / PSO / トポロジの設定）
	void CommonDrawSetting();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

	// view * 正射影行列（解像度固定なので全スプライト共通。Initialize で1回だけ作る）
	const Matrix4x4& GetViewProjectionMatrix() const { return viewProjectionMatrix_; }

private:
	void CreateRootSignature();
	void CreateGraphicsPipeline();

private:
	DirectXCommon* dxCommon_ = nullptr;
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
	Microsoft::WRL::ComPtr<ID3D12Resource> lightResource_;
	Matrix4x4 viewProjectionMatrix_{};
};
