#include "Object3d.h"
#include "3d/Model.h"
#include "3d/ModelManager.h"
#include "3d/Object3dCommon.h"
#include "base/DirectXCommon.h"
#include <cassert>

void Object3d::Initialize(Object3dCommon* object3dCommon)
{
	assert(object3dCommon);
	object3dCommon_ = object3dCommon;

	// このオブジェクト専用の WVP / World 用 CBV
	transformationMatrixResource_ = object3dCommon_->GetDxCommon()->CreateBufferResource(
		(sizeof(TransformationMatrix) + 0xff) & ~0xff);
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));

	worldMatrix_ = Matrix4x4::MakeIdentity4x4();
	transformationMatrixData_->WVP = Matrix4x4::MakeIdentity4x4();
	transformationMatrixData_->World = Matrix4x4::MakeIdentity4x4();
}

void Object3d::Update(const Matrix4x4& viewProjectionMatrix)
{
	worldMatrix_ = Matrix4x4::MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
	transformationMatrixData_->World = worldMatrix_;
	transformationMatrixData_->WVP = Matrix4x4::Multiply(worldMatrix_, viewProjectionMatrix);
}

void Object3d::Draw()
{
	if (!model_) {
		return;
	}

	object3dCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootConstantBufferView(
		1, transformationMatrixResource_->GetGPUVirtualAddress());

	model_->Draw();
}

void Object3d::SetModel(const std::string& filename, const std::string& directoryPath)
{
	model_ = ModelManager::GetInstance()->FindModel(filename, directoryPath);
	assert(model_ && "ModelManager::LoadModel で先に読み込んでください");
}
