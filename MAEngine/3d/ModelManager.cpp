#include "ModelManager.h"
#include "3d/Model.h"
#include "3d/ModelCommon.h"
#include <cassert>
#include <filesystem>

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

std::string ModelManager::MakeKey(const std::string& filename, const std::string& directoryPath)
{
	return (std::filesystem::path(directoryPath) / filename).lexically_normal().generic_string();
}

void ModelManager::LoadModel(const std::string& filename, const std::string& directoryPath)
{
	assert(modelCommon_);

	const std::string key = MakeKey(filename, directoryPath);

	// 読み込み済みなら二重に読み込まない
	if (models_.contains(key)) {
		return;
	}

	auto model = std::make_unique<Model>();
	model->Initialize(modelCommon_.get(), directoryPath, filename);
	models_.insert(std::make_pair(key, std::move(model)));
}

Model* ModelManager::FindModel(const std::string& filename, const std::string& directoryPath)
{
	auto it = models_.find(MakeKey(filename, directoryPath));
	if (it != models_.end()) {
		return it->second.get();
	}
	return nullptr;
}
