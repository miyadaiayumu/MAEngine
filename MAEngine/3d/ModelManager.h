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

	// directoryPath 内の filename を読み込む(読み込み済みなら何もしない)
	// キーは「directoryPath/filename」を正規化した相対パスなので、別フォルダの同名ファイルは別モデルになる
	void LoadModel(const std::string& filename, const std::string& directoryPath = "resources");

	// 読み込み済みモデルを取得。未読み込みなら nullptr(LoadModel と同じ directoryPath を渡す)
	Model* FindModel(const std::string& filename, const std::string& directoryPath = "resources");

private:
	// "resources" + "fence.obj" → "resources/fence.obj"(区切り文字・"./" を正規化)
	static std::string MakeKey(const std::string& filename, const std::string& directoryPath);

	ModelManager() = default;
	~ModelManager() = default;
	ModelManager(const ModelManager&) = delete;
	ModelManager& operator=(const ModelManager&) = delete;

private:
	std::unique_ptr<ModelCommon> modelCommon_;
	std::map<std::string, std::unique_ptr<Model>> models_;
};
