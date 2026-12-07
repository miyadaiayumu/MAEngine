#include "Model.h"
#include "3d/ModelCommon.h"
#include "base/DirectXCommon.h"
#include "base/TextureManager.h"
#include <cassert>
#include <cstring>
#include <fstream>
#include <sstream>

namespace {
	// マテリアルに map_Kd が無いときに使う白テクスチャ
	const char* kFallbackTexturePath = "resources/white.png";
}

void Model::Initialize(ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename)
{
	assert(modelCommon);
	modelCommon_ = modelCommon;
	DirectXCommon* dxCommon = modelCommon_->GetDxCommon();

	// OBJ 読み込み(ここで1回だけファイルを読む)
	ModelData modelData = LoadObjFile(directoryPath, filename);

	// メッシュごとに頂点バッファとテクスチャを用意
	for (const MeshData& mesh : modelData.meshes) {
		MeshResource res{};
		const size_t sizeInBytes = sizeof(VertexData) * mesh.vertices.size();

		res.vertexBuffer = dxCommon->CreateBufferResource(sizeInBytes);
		res.vertexBufferView.BufferLocation = res.vertexBuffer->GetGPUVirtualAddress();
		res.vertexBufferView.SizeInBytes = static_cast<UINT>(sizeInBytes);
		res.vertexBufferView.StrideInBytes = sizeof(VertexData);
		res.vertexCount = static_cast<UINT>(mesh.vertices.size());

		VertexData* mapped = nullptr;
		res.vertexBuffer->Map(0, nullptr, reinterpret_cast<void**>(&mapped));
		std::memcpy(mapped, mesh.vertices.data(), sizeInBytes);
		res.vertexBuffer->Unmap(0, nullptr);

		// テクスチャは TextureManager が一括管理(同じ画像は1回しか読まれない)
		const std::string& texPath = mesh.material.textureFilePath.empty()
			? std::string(kFallbackTexturePath)
			: mesh.material.textureFilePath;
		res.textureIndex = TextureManager::GetInstance()->LoadTexture(texPath);

		meshes_.push_back(std::move(res));
	}

	// マテリアル用 CBV(256バイト境界)
	materialResource_ = dxCommon->CreateBufferResource((sizeof(Material) + 0xff) & ~0xff);
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));
	materialData_->color = { 1.0f, 1.0f, 1.0f, 1.0f };
	materialData_->enableLighting = true;
	materialData_->lightingType = 1;
	materialData_->uvTransform = Matrix4x4::MakeIdentity4x4();
}

void Model::Draw()
{
	ID3D12GraphicsCommandList* commandList = modelCommon_->GetDxCommon()->GetCommandList();

	commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());

	for (const MeshResource& mesh : meshes_) {
		commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandleGPU(mesh.textureIndex));
		commandList->IASetVertexBuffers(0, 1, &mesh.vertexBufferView);
		commandList->DrawInstanced(mesh.vertexCount, 1, 0, 0);
	}
}

std::map<std::string, MaterialData> Model::LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename)
{
	std::map<std::string, MaterialData> materials;
	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());

	// 現在読んでいる newmtl の名前(newmtl より前に map_Kd があっても無視する)
	std::string currentName;

	std::string line;
	while (std::getline(file, line)) {
		std::string identifier;
		std::stringstream lineStream(line);
		lineStream >> identifier;

		if (identifier == "newmtl") {
			lineStream >> currentName;
			materials[currentName]; // テクスチャなしのマテリアルも登録しておく
		} else if (identifier == "map_Kd" && !currentName.empty()) {
			std::string textureFilename;
			lineStream >> textureFilename;
			materials[currentName].textureFilePath = directoryPath + "/" + textureFilename;
		}
	}
	return materials;
}

ModelData Model::LoadObjFile(const std::string& directoryPath, const std::string& filename)
{
	ModelData modelData;
	std::vector<Vector4> positions;
	std::vector<Vector3> normals;
	std::vector<Vector2> texcoords;

	std::ifstream file(directoryPath + "/" + filename);
	assert(file.is_open());

	modelData.meshes.emplace_back();
	MeshData* currentMesh = &modelData.meshes.back();
	std::map<std::string, MaterialData> materials; // mtllib で読み込んだマテリアル一覧

	std::string line;
	while (std::getline(file, line)) {
		std::string identifier;
		std::stringstream lineStream(line);
		lineStream >> identifier;

		if (identifier == "v") {
			Vector4 position;
			lineStream >> position.x >> position.y >> position.z;
			position.w = 1.0f;
			position.x *= -1.0f; // 右手系 → 左手系
			positions.push_back(position);
		} else if (identifier == "vt") {
			Vector2 texcoord;
			lineStream >> texcoord.u >> texcoord.v;
			texcoord.v = 1.0f - texcoord.v;
			texcoords.push_back(texcoord);
		} else if (identifier == "vn") {
			Vector3 normal;
			lineStream >> normal.x >> normal.y >> normal.z;
			normal.x *= -1.0f;
			normals.push_back(normal);
		} else if (identifier == "mtllib") {
			std::string mtlFilename;
			lineStream >> mtlFilename;
			materials = LoadMaterialTemplateFile(directoryPath, mtlFilename);
		} else if (identifier == "usemtl") {
			// すでに頂点が入っているメッシュなら、新しいメッシュに切り替える
			if (!currentMesh->vertices.empty()) {
				modelData.meshes.emplace_back();
				currentMesh = &modelData.meshes.back();
			}
			// usemtl の名前で、読み込み済みマテリアルから該当するものを探して適用
			std::string materialName;
			lineStream >> materialName;
			auto it = materials.find(materialName);
			if (it != materials.end()) {
				currentMesh->material = it->second;
			}
		} else if (identifier == "f") {
			VertexData triangle[3];
			for (int32_t i = 0; i < 3; ++i) {
				std::string vertexDefinition;
				lineStream >> vertexDefinition;

				std::stringstream vertexStream(vertexDefinition);
				std::string indexString;
				std::vector<int32_t> indices;
				while (std::getline(vertexStream, indexString, '/')) {
					indices.push_back(indexString.empty() ? 0 : std::stoi(indexString));
				}
				assert(indices.size() >= 3); // v/vt/vn 形式のみ対応

				triangle[i].position = positions[indices[0] - 1];
				triangle[i].texcoord = texcoords[indices[1] - 1];
				triangle[i].normal = normals[indices[2] - 1];
			}
			// 左手系に合わせて頂点順を逆にして追加
			currentMesh->vertices.push_back(triangle[2]);
			currentMesh->vertices.push_back(triangle[1]);
			currentMesh->vertices.push_back(triangle[0]);
		}
	}

	// 頂点が1つも入らなかったメッシュは捨てる(Map/Draw で 0 サイズになるため)
	std::erase_if(modelData.meshes, [](const MeshData& m) { return m.vertices.empty(); });

	return modelData;
}
