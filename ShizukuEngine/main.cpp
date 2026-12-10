#include "ShizukuEngine/ShizukuEngine.h"
#include <imgui.h>


const int32_t kClineWidth = 1280;
const int32_t kClineHeight = 720;


int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	std::unique_ptr<ShizukuEngine>engine = std::make_unique<ShizukuEngine>();
	engine->Initialize(kClineWidth, kClineHeight, L"ShizukuEngine");

	//---------- 読み込み ----------
	int terrain = engine->LoadModel("resources/terrain/terrain.obj");//地面
	int gravestone = engine->LoadModel("resources/Gravestone/Gravestone.fbx");//確認用のモデル

	//---------- 確認用のモデルの置き方（ImGuiで変えられる） ----------
	Vector3 modelPos = { 0.0f, 0.0f, 0.0f };
	Vector3 modelRot = { 0.0f, 0.0f, 0.0f };
	Vector3 modelScale = { 1.0f, 1.0f, 1.0f };

	//---------- ワイヤーフレームで描くかどうか ----------
	bool isModelWireframe = true;//確認用のモデル
	bool isTerrainWireframe = false;//地面

	MSG msg{};
	while (msg.message != WM_QUIT) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {

			engine->Update();

			engine->PreDraw();

			//---------- 地面 ----------
			if (isTerrainWireframe) {
				engine->DrawWireframeModel(
					terrain,
					{ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 2.0f, 2.0f, 2.0f }
				);
			}
			else {
				engine->DrawModel(
					terrain,
					{ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 2.0f, 2.0f, 2.0f }
				);
			}

			//---------- 確認用のモデル ----------
			if (isModelWireframe) {
				engine->DrawWireframeModel(gravestone, modelPos, modelRot, modelScale);
			}
			else {
				engine->DrawModel(gravestone, modelPos, modelRot, modelScale);
			}

#ifdef USE_IMGUI
			ImGui::Begin("ワイヤーフレームの確認");
			ImGui::Checkbox("モデルをワイヤーフレームで描く", &isModelWireframe);
			ImGui::Checkbox("地面をワイヤーフレームで描く", &isTerrainWireframe);
			ImGui::Separator();
			ImGui::Text("モデル番号: 地面 %d / モデル %d", terrain, gravestone);
			ImGui::DragFloat3("モデルの位置", &modelPos.x, 0.05f);
			ImGui::SliderAngle("モデルの回転 Y", &modelRot.y, -180.0f, 180.0f);
			ImGui::DragFloat3("モデルの大きさ", &modelScale.x, 0.01f, 0.001f, 100.0f);
			ImGui::End();
#endif

			engine->PostDraw();

		}
	}
	return 0;
}
