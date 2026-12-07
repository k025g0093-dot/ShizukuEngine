#pragma once
#include "GameScene.h"
#include "TitleScene.h"
#include "GameOver.h"
#include "GameClear.h"
#include <memory>

class ShizukuEngine;

class SceneManger
{
public:

	~SceneManger();

	void Initialize(ShizukuEngine* engine);

	void UpdateScene(float dt);

	void DrawModel();

private:
	int sceneNo;
	std::unique_ptr<IScene> sceneArr[4];

	ShizukuEngine* mEngine = nullptr;
	int currentSceneNo;
	int prevSceneNo;

};

