#include "SceneManger.h"
#include "../ShizukuEngine/ShizukuEngine.h"

void SceneManger::Initialize(ShizukuEngine *engine) {

	mEngine = engine;
	title = new TitleScene;
	title->Initialize(mEngine);

}


void SceneManger::ChangeScene() {

	switch (scene) {
	case Scene::kTitle:
		if (title->IsFinished()) {
			scene = Scene::kGame;
			delete title;
			title = nullptr;

			gameScene = new GameScene;
			gameScene->Initialize(mEngine);
		}
		break;
	case Scene::kGame:

		if (gameScene->IsClear()) {
			/*ゲームクリア時の処理*/
			if (gameScene->IsFinished()) {
				scene = Scene::kGameClear;
				delete gameScene;
				gameScene = nullptr;

				clear = new GameClear;
				clear->Initialize(mEngine);
			}

		}
		else {
			/*ゲームオーバー時の処理*/
			if (gameScene->IsFinished()) {
				scene = Scene::kGameOver;
				delete gameScene;
				gameScene = nullptr;

				gameOver = new GameOver;
				gameOver->Initialize(mEngine);
			}
		}
		break;

	case SceneManger::Scene::kGameOver:

		if (gameOver->IsFinished()) {
			scene = Scene::kTitle;
			delete gameOver;
			gameOver = nullptr;

			title = new TitleScene;
			title->Initialize(mEngine);
		}

	default:
		break;
	}
}


#pragma region ゲームの更新処理
void SceneManger::UpdateScene() {
	switch (scene) {
	case Scene::kTitle: // タイトル

		title->Update(1.0f / 60.0f);
		break;
	case Scene::kGame: // ゲーム中

		gameScene->Update(1.0f / 60.0f);
		break;

	case Scene::kGameClear: // ゲームクリア
		clear->Update(1.0f / 60.0f);
		break;

	case Scene::kGameOver: // ゲームオーバー
		gameOver->Update(1.0f / 60.0f);
		break;

	default:
		break;
	}
}
#pragma endregion

#pragma region ゲームの描画
void SceneManger::DrawScene() {
	switch (scene) {
	case Scene::kTitle: // タイトル

		title->Draw();
		break;
	case Scene::kGame: // ゲーム中

		gameScene->Draw();
		break;
	case Scene::kGameClear: // ゲームクリア
		clear->Draw();
		break;

	case Scene::kGameOver: // ゲームオーバー
		gameOver->Draw();

		break;

	default:
		break;
	}
}
#pragma endregion

