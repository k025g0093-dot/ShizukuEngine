#include "ShizukuEngine/ShizukuEngine.h"
#include <Windows.h>
#include <psapi.h>
#include <array>
#include <random>
#include <vector>
#include <imgui.h>

#pragma comment(lib, "psapi.lib")

const int32_t kClineWidth = 1280;
const int32_t kClineHeight = 720;

// このプロセスが使っているメモリ量(MB)を取得する
float GetProcessMemoryMB() {
	PROCESS_MEMORY_COUNTERS_EX counters{};
	BOOL isSucceeded = GetProcessMemoryInfo(
		GetCurrentProcess(),
		reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters),
		sizeof(counters)
	);
	if (!isSucceeded) { return 0.0f; }
	return static_cast<float>(counters.PrivateUsage) / (1024.0f * 1024.0f);
}

struct Player {
	Vector3 pos;
	Vector3 rot;
	Vector3 scal;
};
struct Enemy {
	Vector3 pos;
	Vector3 rot;
	Vector3 scal;
};

void DebugPrintHit(bool isHit) {
	if (isHit) {
		OutputDebugStringA("[Collision] Hit!\n");
	}
}

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	ShizukuEngine* engine = new ShizukuEngine(kClineWidth, kClineHeight, L"LE2B_29_ヤマト_ユウヤ");

	//---------- 読み込み ----------
	int tex = engine->LoadTexture("resources/uvChecker.png");
	int model = engine->LoadModel("resources/fbx/Dragon 2.5_fbx.fbx");//失敗したら-1（DrawModelは何もしない）
	int skinnedModel = engine->LoadSkinnedModel("resources/Flair/Flair.dae");

	//1体目用のアニメのデータを2つ読み込む（データだけなので、ここでは進まない）
	int animeFlair = engine->LoadAnimation("resources/Flair/Flair.dae", skinnedModel);
	int animeBreak = engine->LoadAnimation("resources/new/Breakdance 1990.dae", skinnedModel);

	//1体目の再生役（キャラ1体につき1つ）。最初は Flair で始める
	int playerAnimator = engine->CreateAnimator(animeFlair);

	int skinnedModel2 = engine->LoadSkinnedModel("resources/new/Breakdance 1990.dae");
	int anime2 = engine->LoadAnimation("resources/new/Breakdance 1990.dae", skinnedModel2);

	//2体目の再生役
	int enemyAnimator = engine->CreateAnimator(anime2);

	assert(skinnedModel != -1 && "スキンモデルの読み込みに失敗");
	int terrain = engine->LoadModel("resources/terrain/terrain.obj");
	int particle = engine->LoadModel("resources/paticle/fence.obj");
	int skyDome = engine->LoadModel("resources/skyDome/skyDome.fbx");

	Emitter emitter{};
	emitter.position = { 0.0f, -2.0f, 0.0f };
	emitter.count = 1;
	emitter.velocityRange = { 0.5f, 2.0f, 0.5f };
	emitter.frequency = 0.2f;
	emitter.color = { 0.0f,0.50f,0.50f,1.0f };
	int file = engine->CreateEmitter(emitter, particle, emitter.color); // あとは毎フレーム自動で出て、動いて、描かれる

	//上向きの場（範囲の中だけ粒が上に流れる）
	AccelerationField field{};
	field.acceleration = { 0.0f, 9.0f, 0.0f };
	field.area.min = { -2.0f, -2.0f, -2.0f };
	field.area.max = { 2.0f, 2.0f,  2.0f };
	engine->CreateAccelerationField(field, file);

	std::vector<OBB>playerObb{};
	std::vector<OBB>enemyObb{};
	Player player;
	Enemy enemy;

	player.scal = { 1,1,1 };
	enemy.scal = { 1,1,1 };

	const float kMoveSpeed = 0.05f;

	Vector3 pos{ 0,0,0 };

	//モデルを回して立体感を確認する用
	float modelRotateY = 0.0f;

	SoundData soundData = engine
		->LoadSound("resources/fanfare.wav");


	MSG msg{};
	while (msg.message != WM_QUIT) {
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {

			engine->Update();

			//1キーと2キーで、1体目の再生役の中身を差し替える（頭から再生される）
			Input input = engine->GetInput();
			if (input.GetKeyDown('1')) { engine->ChangeAnimation(playerAnimator, animeFlair,false); }
			if (input.GetKeyDown('2')) { engine->ChangeAnimation(playerAnimator, animeBreak); }

			playerObb = engine->CreateAnimationModelOBBsCollision(
				skinnedModel, playerAnimator,
				player.pos, player.rot, player.scal
			);
			enemyObb = engine->CreateAnimationModelOBBsCollision(
				skinnedModel2, enemyAnimator,
				enemy.pos, enemy.rot, enemy.scal
			);

			DebugPrintHit(engine->IsAnimationOBBsToAnimationOBBs(playerObb, enemyObb));


			if (input.GetKey('W')) { player.pos.z += kMoveSpeed; }
			if (input.GetKey('S')) { player.pos.z -= kMoveSpeed; }
			if (input.GetKey('A')) { player.pos.x -= kMoveSpeed; }
			if (input.GetKey('D')) { player.pos.x += kMoveSpeed; }

			modelRotateY += 0.0f;

			engine->PreDraw();

			//---------- モデル ----------
			engine->DrawModel(
				skyDome,
				{ 0.0f, 0.0f, 0.0f },
				{ 0.0f, modelRotateY, 0.0f },
				{ 1.0f, 1.0f, 1.0f },
				{ 1.0f, 1.0f, 1.0f, 1.0f }
			);

			engine->DrawModel(
				terrain,
				{ 0.0f, 0.0f, 0.0f },
				{ 0.0f, modelRotateY, 0.0f },
				{ 2.0f, 2.0f, 2.0f },
				{ 1.0f, 1.0f, 1.0f, 1.0f }
			);

			engine->DrawSkinnedModel(
				skinnedModel,
				playerAnimator,//1体目の再生役の今の姿勢で描く
				player.pos, player.rot, player.scal,
				{ 1.0f, 1.0f, 1.0f, 1.0f }
			);

			engine->DrawSkinnedModel(
				skinnedModel2,
				enemyAnimator,
				enemy.pos, enemy.rot, enemy.scal,
				{ 1.0f, 1.0f, 1.0f, 1.0f }
			);

			//---------- 範囲指定の切り取りの確認 ----------
			//uvChecker.png は 512×512。どれも画面には 256×256（最後だけ 256×128）で出す

			//比べる用：切り取らずに全体を出す
			engine->DrawSprite({ 20.0f, 20.0f }, 0.0f, 256.0f, 256.0f, { 1.0f, 1.0f, 1.0f, 1.0f }, tex);

			//左上の 1/4 を切り取る（左上 (0, 0)、幅 256、高さ 256）
			engine->DrawSpriteRect(
				{ 296.0f, 20.0f },//画面に出す位置
				{ 0.0f, 0.0f },//切り取りの左上（ピクセル）
				{ 256.0f, 256.0f },//切り取る幅・高さ（ピクセル）
				0.0f,
				{ 256.0f, 256.0f },//画面に出す大きさ
				{ 1.0f, 1.0f, 1.0f, 1.0f }, tex
			);

			//右下の 1/4 を切り取る（左上 (256, 256)、幅 256、高さ 256）
			engine->DrawSpriteRect(
				{ 572.0f, 20.0f },
				{ 256.0f, 256.0f },
				{ 256.0f, 256.0f },
				0.0f,
				{ 512.0f, 512.0f },
				{ 1.0f, 1.0f, 1.0f, 1.0f }, tex
			);

			//横長に切り取る（左上 (128, 0)、幅 256、高さ 128）。縦と横で違う値が正しく使われているかの確認
			engine->DrawSpriteRect(
				{ 848.0f, 20.0f },
				{ 128.0f, 0.0f },
				{ 256.0f, 128.0f },
				0.0f,
				{ 256.0f, 128.0f },
				{ 1.0f, 1.0f, 1.0f, 1.0f }, tex
			);

			engine->PostDraw();

			if (input.GetKeyDown(VK_SPACE)) {
				engine->SoundPlay(soundData);
			}

			if (input.GetKeyDown(VK_ESCAPE)) {
				break;
			}
		}
	}

	delete engine;

	return 0;
}