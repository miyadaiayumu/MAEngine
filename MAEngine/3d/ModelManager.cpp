#include "ModelManager.h"
#include "3d/Model.h"
#include "3d/ModelCommon.h"
#include <cassert>

ModelManager* ModelManager::GetInstance()
{
	static ModelManager instance;
	return &instance;
}

void ModelManager::Initialize(DirectXCommon* dxCommon)
{
	modelCommon_ = std::make_unique<ModelCommon>();
	modelCommon_->Initialize(dxCommon);
}

void ModelManager::Finalize()
{
	models_.clear();
	modelCommon_.reset();
}

void ModelManager::LoadModel(const std::string& filename, const std::string& directoryPath)
{
	assert(modelCommon_);

	// 読み込み済みなら二重に読み込まない
	if (models_.contains(filename)) {
		return;
	}

	auto model = std::make_unique<Model>();
	model->Initialize(modelCommon_.get(), directoryPath, filename);
	models_.insert(std::make_pair(filename, std::move(model)));
}

Model* ModelManager::FindModel(const std::string& filename)
{
	auto it = models_.find(filename);
	if (it != models_.end()) {
		return it->second.get();
	}
	return nullptr;
}
