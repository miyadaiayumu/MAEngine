#pragma once
#include <map>
#include <memory>
#include <string>

class DirectXCommon;
class ModelCommon;
class Model;

// 3Dモデルデータを一括管理するシングルトン
// ・同じファイルは1回しか読み込まない(Object3d 1個ごとに読み込まない)
// ・Object3d は FindModel で「読み込み済みモデルへのポインタ」を受け取って使い回す
class ModelManager
{
public:
	static ModelManager* GetInstance();

	// TextureManager::Initialize の後に呼ぶ
	void Initialize(DirectXCommon* dxCommon);
	void Finalize();

	// "fence.obj" のようなファイル名でモデルを読み込む(読み込み済みなら何もしない)
	// directoryPath 内の filename を探す。キーは filename
	void LoadModel(const std::string& filename, const std::string& directoryPath = "resources");

	// 読み込み済みモデルを取得。未読み込みなら nullptr
	Model* FindModel(const std::string& filename);

private:
	ModelManager() = default;
	~ModelManager() = default;
	ModelManager(const ModelManager&) = delete;
	ModelManager& operator=(const ModelManager&) = delete;

private:
	std::unique_ptr<ModelCommon> modelCommon_;
	std::map<std::string, std::unique_ptr<Model>> models_;
};
