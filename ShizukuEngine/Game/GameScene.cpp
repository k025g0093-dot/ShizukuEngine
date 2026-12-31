#include "GameScene.h"

void GameScene::Initialize(ShizukuEngine* engine) {
	mEngine = engine;

	//作り直すと、前の Fade は unique_ptr が自動で消す
	mFade = std::make_unique<Fade>();
	mFade->Initialize(mEngine);
	mPhese = Phese::kFadeIn;

	mFade->Start(Fade::Status::FadeIn, 1.0f);


	//モデル読み込み
	field = mEngine->LoadModel("resources/terrain/terrain.obj");//地面（field.obj は resources に無いので terrain を使う）
	player = mEngine->LoadSkinnedModel("resources/Flair/Flair.dae");
	dancce = mEngine->LoadAnimation("resources/Flair/Flair.dae", player);
	dancce = mEngine->CreateAnimator(dancce);

	bulletModel = mEngine->LoadModel("resources/bullet/bullet.fbx");
	enemyMode = mEngine->LoadModel("resources/enemy/enemy.fbx");

	allyEnemys.clear();

	mSpawnCount = 0;

	mPlayer.Initialize(player, dancce, Vector3{ 0.0f,0.0f,0.0f });
	mFollowCamera.Initialize(mPlayer.GetPosition());

	mEngine->LoadSceneData("GAMESCENE");

}

void GameScene::Update(float dt) {

	mFade->Update();

	if (mEngine->GetInput().GetKeyDown(VK_SPACE)&& mIsLocked) {
		mIsLocked = false;
		mEngine->SetCursorLocked(mIsLocked);
	}
	else {
		mIsLocked = true;
		mEngine->SetCursorLocked(mIsLocked);
	}

		switch (mPhese)
		{
		case Phese::kFadeIn:

			if (mFade->IsFinished()) {
				mPhese = Phese::kMain;
			}

			break;
		case Phese::kMain:

			Run(dt);

			if (mPlayer.GetHp() < 0) {
				sceneNo = GAMEOVER;
				mFade->Start(Fade::Status::FadeOut, 1.0f);
				mPhese = Phese::kFadeOut;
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

void GameScene::Draw() {

	mFade->Draw();

	mEngine->DrawModel(field, {}, {}, { 2,2,2 }, { 1,1,1,1 });//地面

	mPlayer.Draw(mEngine);

	for (const std::unique_ptr<PlayerBullet>& bullet : allyBullets) {
		mEngine->DrawModel(
			bulletModel, bullet->GetPosition(),
			{ 0.0f, bullet->GetRotationY(), 0.0f },
			{ 1,1,1 }, { 1,1,1,1 });
	}

	for (const std::unique_ptr<Enemy>& enemy : allyEnemys) {
		enemy->Draw(mEngine);
	}
	for (const std::unique_ptr<MiniBoss>& miniBoss : allyMiniBoss) {
		miniBoss->Draw(mEngine);
	}


}

void GameScene::Run(float dt) {

	PlayerCommand cmd = mInputMapper.Make(mEngine->GetInput());
	mPlayer.Update(cmd, dt);

	if (mPlayer.IsShotThisFrame()) {
		std::unique_ptr<PlayerBullet> newBullet = std::make_unique<PlayerBullet>();
		newBullet->Initialize(bulletModel, mPlayer.GetPosition(), cmd.aim);
		AddAllyBullet(std::move(newBullet));//持ち主をリストに渡す
	}

	mEngine->GetCamera().SetCameraRot(
		mFollowCamera.UpdateRotate(cmd.aim)
	);

	mEngine->GetCamera().SetCameraPos(
		mFollowCamera.UpdatePos(mPlayer.GetPosition())
	);


	//リストから外すと、unique_ptr が中身を自動で消す（delete は要らない）
	allyBullets.remove_if([](const std::unique_ptr<PlayerBullet>& bullet) {
		return !bullet->IsAcctiveFrame();
		});

	allyEnemys.remove_if([](const std::unique_ptr<Enemy>& enemy) {
		return enemy->GetHp() < 0;
		});

	allyMiniBoss.remove_if([](const std::unique_ptr<MiniBoss>& miniBoss) {
		return miniBoss->GetHp() < 0;
		});

	for (const std::unique_ptr<PlayerBullet>& bullet : allyBullets) {
		bullet->Update(dt);
	}

	for (const std::unique_ptr<Enemy>& enemy : allyEnemys) {
		enemy->Update(mPlayer.GetPosition(), dt);
	}

	for (const std::unique_ptr<MiniBoss>& miniBoss : allyMiniBoss) {
		miniBoss->Update(mPlayer.GetPosition(), dt);
	}

	mSpawnTimer += dt;
	if (mSpawnTimer >= mSpawnInterval) {
		mSpawnTimer = 0.0f;
		if (allyEnemys.size() < mMaxEnemyCount) {
			SpwanEnemy();
			SpwanMiniBoss();
		}
	}

	AllCollision();

}




void GameScene::AddAllyBullet(std::unique_ptr<PlayerBullet> bullet) {
	allyBullets.push_back(std::move(bullet));
}

void GameScene::SpwanEnemy() {
	Vector3 spawnPosition{};
	Enemy::Type type = Enemy::Type::kChase;
	switch (mSpawnCount % 4)
	{
	case 0:
		spawnPosition = { 50.0f,0.0f,50.0f };
		break;
	case 1:
		spawnPosition = { -50.0f,0.0f,50.0f };
		break;
	case 2:
		spawnPosition = { 50.0f,0.0f,-50.0f };
		break;
	case 3:
		spawnPosition = { -50.0f,0.0f,-50.0f };
		break;
	default:
		break;
	}
	if (mSpawnCount % 5 == 1) {
		type = Enemy::Type::kRanged;
	}
	// ザコ敵生成
	std::unique_ptr<Enemy> newEnemy = std::make_unique<Enemy>();
	newEnemy->Initialize(
		enemyMode, -1,
		spawnPosition,
		type
	);
	allyEnemys.push_back(std::move(newEnemy));
	mSpawnCount++;
}


void GameScene::SpwanMiniBoss() {

	Vector3 spawnPosition{};

	spawnPosition.x = mEngine->RandomFloat(mPlayer.GetPosition().x - 20, mPlayer.GetPosition().x + 20);
	spawnPosition.y = 0.0f;
	spawnPosition.z = mEngine->RandomFloat(mPlayer.GetPosition().z - 20, mPlayer.GetPosition().z + 20);

	std::unique_ptr<MiniBoss> newMiniBoss = std::make_unique<MiniBoss>();
	newMiniBoss->Initialize(
		enemyMode, -1,
		spawnPosition
	);
	allyMiniBoss.push_back(std::move(newMiniBoss));
	mSpawnCount++;

}

/*当たり判定*/

void GameScene::AllCollision() {

	/*敵とプレイヤーの当たり判定*/
	for (const std::unique_ptr<Enemy>& enemy : allyEnemys) {
		OBB enemyObb{};
		enemyObb.center = enemy->GetPosition();
		enemyObb.orientations[0] = { 1,0,0 };
		enemyObb.orientations[1] = { 0,1,1 };
		enemyObb.orientations[2] = { 0,0,1 };
		enemyObb.size = { 1.0f,1.0f,1.0f };

		OBB playerObb{};
		playerObb.center = mPlayer.GetPosition();
		playerObb.orientations[0] = { 1,0,0 };
		playerObb.orientations[1] = { 0,1,1 };
		playerObb.orientations[2] = { 0,0,1 };
		playerObb.size = { 1.0f,1.0f,1.0f };

		if (mEngine->IsOBBToOBB(playerObb, enemyObb)) {

			Vector3 pos = mPlayer.GetPosition();
			pos += 0.5f;
			mPlayer.UpDateDamage();
			mPlayer.SetPosition(pos);
		}
	}

	/*敵とプレイヤーの弾の当たり判定*/
	for (const std::unique_ptr<Enemy>& enemy : allyEnemys) {
		OBB enemyObb{};
		enemyObb.center = enemy->GetPosition();
		enemyObb.orientations[0] = { 1,0,0 };
		enemyObb.orientations[1] = { 0,1,1 };
		enemyObb.orientations[2] = { 0,0,1 };
		enemyObb.size = { 1.0f,1.0f,1.0f };
		for (const std::unique_ptr<PlayerBullet>& bullet : allyBullets) {

			OBB playerBulletObb{};
			playerBulletObb.center = bullet->GetPosition();
			playerBulletObb.orientations[0] = { 1,0,0 };
			playerBulletObb.orientations[1] = { 0,1,1 };
			playerBulletObb.orientations[2] = { 0,0,1 };
			playerBulletObb.size = { 1.0f,1.0f,1.0f };

			if (mEngine->IsOBBToOBB(playerBulletObb, enemyObb)) {
				enemy->UpDateDamage();
			}
		}
	}
	for (const std::unique_ptr<MiniBoss>& miniBoss : allyMiniBoss) {
		OBB miniBossObb{};
		miniBossObb.center = miniBoss->GetPosition();
		miniBossObb.orientations[0] = { 1,0,0 };
		miniBossObb.orientations[1] = { 0,1,1 };
		miniBossObb.orientations[2] = { 0,0,1 };
		miniBossObb.size = { 2.5f,2.5f,2.5f };

		OBB playerObb{};
		playerObb.center = mPlayer.GetPosition();
		playerObb.orientations[0] = { 1,0,0 };
		playerObb.orientations[1] = { 0,1,1 };
		playerObb.orientations[2] = { 0,0,1 };
		playerObb.size = { 1.0f,1.0f,1.0f };

		if (mEngine->IsOBBToOBB(playerObb, miniBossObb)) {

			Vector3 pos = mPlayer.GetPosition();
			pos += 0.5f;
			mPlayer.UpDateDamage();
			mPlayer.SetPosition(pos);
		}
	}

	/*敵とプレイヤーの弾の当たり判定*/
	for (const std::unique_ptr<MiniBoss>& miniBoss : allyMiniBoss) {
		OBB miniBossObb{};
		miniBossObb.center = miniBoss->GetPosition();
		miniBossObb.orientations[0] = { 1,0,0 };
		miniBossObb.orientations[1] = { 0,1,1 };
		miniBossObb.orientations[2] = { 0,0,1 };
		miniBossObb.size = { 2.5f,2.5f,2.5f };
		for (const std::unique_ptr<PlayerBullet>& bullet : allyBullets) {

			OBB playerBulletObb{};
			playerBulletObb.center = bullet->GetPosition();
			playerBulletObb.orientations[0] = { 1,0,0 };
			playerBulletObb.orientations[1] = { 0,1,1 };
			playerBulletObb.orientations[2] = { 0,0,1 };
			playerBulletObb.size = { 1.0f,1.0f,1.0f };

			if (mEngine->IsOBBToOBB(playerBulletObb, miniBossObb)) {
				miniBoss->UpDateDamage();
			}
		}
	}
}