#pragma once
#include <cstddef>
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
// HLSL の cbuffer は float4x4 を 16バイト境界から配置するため、
// lightingType(offset 20) の後ろは 8バイト(float2 相当)のパディングが必要。
// HLSL 側も `float2 padding;` と書いて、C++ と宣言を一致させること。
struct Material {
	Vector4 color;           // offset  0
	int32_t enableLighting;  // offset 16
	int32_t lightingType;    // offset 20
	float padding[2];        // offset 24 (HLSL: float2 padding)
	Matrix4x4 uvTransform;   // offset 32
};
static_assert(offsetof(Material, uvTransform) == 32, "Material: uvTransform は 16バイト境界(32)に置くこと");
static_assert(sizeof(Material) == 96, "Material のサイズが HLSL の cbuffer と一致していません");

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
