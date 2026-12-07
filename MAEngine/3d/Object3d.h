#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include "3d/ModelTypes.h"

class Object3dCommon;
class Model;

// 3Dオブジェクト1個分
// ・座標(Transform)とワールド行列をオブジェクトごとに持つ
// ・モデルデータは ModelManager から借りるだけ(自分ではファイルを読まない)
class Object3d
{
public:
	void Initialize(Object3dCommon* object3dCommon);

	// viewProjectionMatrix = View * Projection。毎フレーム呼ぶ
	void Update(const Matrix4x4& viewProjectionMatrix);

	// 描画(事前に Object3dCommon::CommonDrawSetting() を呼んでおく)
	void Draw();

	// 読み込み済みモデルに切り替える(ModelManager::LoadModel 済みであること)
	// directoryPath は LoadModel に渡したものと同じにする(省略時は "resources")
	void SetModel(const std::string& filename, const std::string& directoryPath = "resources");

	// ---- 座標指定 ----
	void SetScale(const Vector3& scale) { transform_.scale = scale; }
	void SetRotate(const Vector3& rotate) { transform_.rotate = rotate; }
	void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
	const Vector3& GetScale() const { return transform_.scale; }
	const Vector3& GetRotate() const { return transform_.rotate; }
	const Vector3& GetTranslate() const { return transform_.translate; }

	// ImGui などで直接いじる用
	Transform& GetTransform() { return transform_; }

	// このオブジェクトのワールド行列(Update で更新される)
	const Matrix4x4& GetWorldMatrix() const { return worldMatrix_; }

private:
	Object3dCommon* object3dCommon_ = nullptr;
	Model* model_ = nullptr;

	Transform transform_{ { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
	Matrix4x4 worldMatrix_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
	TransformationMatrix* transformationMatrixData_ = nullptr;
};
