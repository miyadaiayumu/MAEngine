#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "3d/ModelTypes.h"

class DirectXCommon;

// 全 Object3d で共通の描画設定(RootSignature・PSO・平行光源)を持つクラス
class Object3dCommon
{
public:
	void Initialize(DirectXCommon* dxCommon);

	// 3Dオブジェクト描画前に1回呼ぶ(RootSignature・PSO・トポロジ・ライトのセット)
	void CommonDrawSetting();

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

	// 平行光源のデータ(ImGui などから変更できる)
	DirectionalLight* GetDirectionalLight() { return directionalLightData_; }

private:
	void CreateRootSignature();
	void CreatePipelineState();

private:
	DirectXCommon* dxCommon_ = nullptr;

	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;

	Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
	DirectionalLight* directionalLightData_ = nullptr;
};
