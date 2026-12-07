#include "SceneManger.h"
#include "../ShizukuEngine/ShizukuEngine.h"

void SceneManger::Initialize(ShizukuEngine *engine) {

	mEngine = engine;
	sceneArr[TITLE] = std::make_unique<TitleScene>();
	sceneArr[GAME] = std::make_unique<GameScene>();
	sceneArr[CLEAR] = std::make_unique<GameClear>();
	sceneArr[GAMEOVER] = std::make_unique<GameOver>();

	sceneNo = TITLE;
	currentSceneNo = sceneNo;
	//エンジンを受け取り、初期化を行う
	sceneArr[currentSceneNo]->Initialize(mEngine);
}

SceneManger::~SceneManger() {}

void SceneManger::UpdateScene(float dt) {

	prevSceneNo = currentSceneNo;
	currentSceneNo= sceneArr[currentSceneNo]->GetSceneNo();

	if (prevSceneNo != currentSceneNo) {
		sceneArr[currentSceneNo]->Initialize(mEngine);
	}

	/*ゲーム全体の更新処理*/
	sceneArr[currentSceneNo]->Update(dt);


}

void SceneManger::DrawModel() {
	/*描画処理*/
	sceneArr[currentSceneNo]->Draw();
}
