#pragma once
class ShizukuEngine;

/*主要シーンのEnum*/
enum SCENE{TITLE,GAME,CLEAR,GAMEOVER};

//基底クラス
class IScene {
protected:
	bool isFinished = false;

	static int sceneNo;


public:

	enum class Phese { kFadeIn, kMain, kFadeOut };

	virtual ~IScene()=default;

	virtual void Initialize(ShizukuEngine* enigne) = 0;

	virtual void Update(float deltaTime)=0;

	virtual void Draw() = 0;

	bool IsFinished()const { return isFinished; }

	//現在のシーンを取得する
	int GetSceneNo();

};

