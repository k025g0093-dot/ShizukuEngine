#include "GameClear.h"

void GameClear::Initialize(ShizukuEngine* engine) {
	mEngine = engine;

	//作り直すと、前の Fade は unique_ptr が自動で消す
	mFade = std::make_unique<Fade>();
	mFade->Initialize(mEngine);
	mPhese = Phese::kFadeIn;

	mFade->Start(Fade::Status::FadeIn, 1.0f);
	mEngine->LoadSceneData("GAMECLEAR");

}

void GameClear::Update(float dt) {

	mFade->Update();

	switch (mPhese)
	{
	case Phese::kFadeIn:

		if (mFade->IsFinished()) {
			mPhese = Phese::kMain;
		}

		break;
	case Phese::kMain:

		if (mEngine->GetInput().GetKeyDown(VK_SPACE)) {
			sceneNo = TITLE;
			mFade->Start(Fade::Status::FadeOut, 1.0f);
			mPhese=Phese::kFadeOut;
		}

		break;
	case Phese::kFadeOut:

		if (mFade->IsFinished()) {
			isFinished = true;
		}

		break;
	default:
		break;
	}



}

void GameClear::Draw() {

	mFade->Draw();

}