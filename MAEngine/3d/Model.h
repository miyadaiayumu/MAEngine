#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include "3d/ModelTypes.h"

class ModelCommon;

// 3Dモデルデータ(頂点・マテリアル・テクスチャ)1つ分
// ファイルからの読み込みは Initialize で1回だけ行い、ModelManager が保持する
class Model
{
public:
	// directoryPath: "resources" など / filename: "fence.obj" など
	void Initialize(ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename);

	// 頂点バッファ・マテリアル・テクスチャをセットして描画する
	// (RootSignature/PSO と、ルートパラメータ 1(WVP)・3(Light) は Object3d 側でセット済みの前提)
	void Draw();

	// モデル共通のマテリアル(色・ライティング)。ImGui などから変更できる
	Material* GetMaterial() { return materialData_; }

private:
	struct MeshResource {
		Microsoft::WRL::ComPtr<ID3D12Resource> vertexBuffer;
		D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
		UINT vertexCount = 0;
		uint32_t textureIndex = 0;
	};

	static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);
	// .mtl 内の全マテリアルを「newmtl の名前 → マテリアル情報」で返す
	static std::map<std::string, MaterialData> LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);

private:
	ModelCommon* modelCommon_ = nullptr;

	std::vector<MeshResource> meshes_;

	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
	Material* materialData_ = nullptr;
};
