#pragma once
#include "GameScene.h"
#include "TitleScene.h"
#include "GameOver.h"
#include "GameClear.h"

class ShizukuEngine;

class SceneManger
{
public:

	void Initialize(ShizukuEngine* engine);

	void ChangeScene();
	void UpdateScene();
	void DrawScene();

private:

	ShizukuEngine* mEngine = nullptr;

	GameScene* gameScene = nullptr;
	TitleScene* title = nullptr;
	GameClear* clear = nullptr;
	GameOver* gameOver = nullptr;

	enum class Scene { kUnknown = 0, kTitle, kGame, kGameClear, kGameOver };

	Scene scene = Scene::kTitle;

};

