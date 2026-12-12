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

	//---------- 歩くアニメーションのモデル ----------
	//モデルとアニメーションは同じファイルから読む
	int walkModel = engine->LoadSkinnedModel("resources/AnimationModel/walkAnimation.fbx");
	int walkAnimation = -1;
	int walkAnimator = -1;
	if (walkModel != -1) {
		walkAnimation = engine->LoadAnimation("resources/AnimationModel/walkAnimation.fbx", walkModel);
	}
	if (walkAnimation != -1) {
		walkAnimator = engine->CreateAnimator(walkAnimation);//ループで再生される
	}
	//モデルとアニメーションの両方がそろったときだけ描く
	const bool isWalkReady = (walkModel != -1 && walkAnimator != -1);

	Vector3 walkPos = { 2.0f, 0.0f, 0.0f };
	Vector3 walkRot = { 0.0f, 0.0f, 0.0f };
	Vector3 walkScale = { 1.0f, 1.0f, 1.0f };
	bool isWalkWireframe = false;

	//---------- 確認用のモデルの置き方（ImGuiで変えられる） ----------
	Vector3 modelPos = { 0.0f, 0.0f, 0.0f };
	Vector3 modelRot = { 0.0f, 0.0f, 0.0f };
	Vector3 modelScale = { 1.0f, 1.0f, 1.0f };

	//---------- ワイヤーフレームで描くかどうか ----------
	bool isModelWireframe = true;//確認用のモデル
	bool isTerrainWireframe = false;//地面

	//---------- アウトライン付きで描くかどうか（ワイヤーフレームのときはワイヤーフレームを優先） ----------
	bool isModelOutline = true;//確認用のモデル
	bool isWalkOutline = true;//歩くモデル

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
			else if (isModelOutline) {
				engine->DrawOutlineModel(gravestone, modelPos, modelRot, modelScale);
			}
			else {
				engine->DrawModel(gravestone, modelPos, modelRot, modelScale);
			}

			//---------- 歩くアニメーションのモデル ----------
			if (isWalkReady) {
				if (isWalkWireframe) {
					engine->DrawWireframeSkinnedModel(walkModel, walkAnimator, walkPos, walkRot, walkScale);
				}
				else if (isWalkOutline) {
					engine->DrawOutlineSkinnedModel(walkModel, walkAnimator, walkPos, walkRot, walkScale);
				}
				else {
					engine->DrawSkinnedModel(walkModel, walkAnimator, walkPos, walkRot, walkScale);
				}
			}

#ifdef USE_IMGUI
			ImGui::Begin("歩くモデル");
			ImGui::Text("スキンモデル %d / アニメーション %d / 再生役 %d", walkModel, walkAnimation, walkAnimator);
			if (!isWalkReady) {
				ImGui::Text("読み込みに失敗したので描いていない");
			}
			ImGui::Checkbox("ワイヤーフレームで描く", &isWalkWireframe);
			ImGui::Checkbox("アウトライン付きで描く", &isWalkOutline);
			ImGui::DragFloat3("位置", &walkPos.x, 0.05f);
			ImGui::SliderAngle("回転 Y", &walkRot.y, -180.0f, 180.0f);
			ImGui::DragFloat3("大きさ", &walkScale.x, 0.001f, 0.001f, 100.0f, "%.3f");
			ImGui::End();

			ImGui::Begin("ワイヤーフレームの確認");
			ImGui::Checkbox("モデルをワイヤーフレームで描く", &isModelWireframe);
			ImGui::Checkbox("地面をワイヤーフレームで描く", &isTerrainWireframe);
			ImGui::Checkbox("モデルをアウトライン付きで描く", &isModelOutline);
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
