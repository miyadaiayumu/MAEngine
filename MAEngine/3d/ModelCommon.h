#pragma once

class DirectXCommon;

// 全 Model で共通して使うもの(DirectXCommon へのポインタ)を持つクラス
class ModelCommon
{
public:
	void Initialize(DirectXCommon* dxCommon);

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

private:
	DirectXCommon* dxCommon_ = nullptr;
};
