#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "math/Matrix4x4.h"
#include "math/Vector3.h"

// ※ main.cpp にあった以下の定義はここへ移動したので、main.cpp 側からは削除すること
//   Vector2 / Vector4 / Transform / Material / TransformationMatrix /
//   DirectionalLight / VertexData / MaterialData / MeshData / ModelData

struct Vector2 {
	float u;
	float v;
};

struct Vector4 {
	float x;
	float y;
	float z;
	float w;
};

struct Transform {
	Vector3 scale;
	Vector3 rotate;
	Vector3 translate;
};

// Object3d.PS.hlsl の Material (b0) と同じ並び
struct Material {
	Vector4 color;
	int32_t enableLighting;
	int32_t lightingType;
	float padding[2];
	Matrix4x4 uvTransform;
};

// Object3d.VS.hlsl の TransformationMatrix (b0) と同じ並び
struct TransformationMatrix {
	Matrix4x4 WVP;
	Matrix4x4 World;
};

// Object3d.PS.hlsl の DirectionalLight (b1) と同じ並び
struct DirectionalLight {
	Vector4 color;
	Vector3 direction;
	float intensity;
};

struct VertexData {
	Vector4 position;
	Vector2 texcoord;
	Vector3 normal;
};

struct MaterialData {
	std::string textureFilePath;
};

// 1つのメッシュ(usemtl 単位)が持つデータ
struct MeshData {
	std::vector<VertexData> vertices;
	MaterialData material;
};

// モデル全体
struct ModelData {
	std::vector<MeshData> meshes;
};
