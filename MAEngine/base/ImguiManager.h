#pragma once

class WinApp;
class DirectXCommon;
class SrvManager;

// ImGui の初期化・フレーム処理・終了をまとめたクラス
// USE_IMGUI が定義されていない構成（Release）では、全メソッドが空の処理になる
class ImGuiManager {
public:
	// 初期化（SrvManager から SRV の番号を1つもらう）
	void Initialize(WinApp* winApp, DirectXCommon* dxCommon, SrvManager* srvManager);
	// フレーム開始（NewFrame）。UIを書く前に呼ぶ
	void Begin();
	// UIを書き終えた後、PreDraw の前に呼ぶ（Render）
	void End();
	// 描画コマンドの発行。PreDraw と PostDraw の間で呼ぶ
	void Draw();
	// 終了処理
	void Finalize();

private:
#ifdef USE_IMGUI
	DirectXCommon* dxCommon_ = nullptr;
#endif
};
