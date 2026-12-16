#include "stdafx.h"
#include "Game.h"
#include "Player.h"
#include "BackGround.h"
#include "GameCamera.h"
#include "GameClear.h"
#include "GameOver.h"
#include "Weapon.h"
#include "Enemy.h"
#include "Emerald.h"
#include "sound/SoundEngine.h"


Game::Game()
{
	//SkyCubeを設定
	//skyCube = NewGO<SkyCube>(0);
	//skyCube->SetType(enSkyCubeType_Wild_Night);//ここでどの背景にするか選ぶ
	//g_renderingEngine->SetAmbientByIBLTexture(skyCube->GetTextureFilePath(), 0.1f);

	g_renderingEngine->SetDirectionLight(0, Vector3(0.0f, -1.0f, 0.0f), Vector3(1.0f, 1.0f, 2.0f));

	//プレイヤーのオブジェクトを作る。
	player = NewGO<Player>(0, "player");

	//ゲームカメラのオブジェクトを作る。
	gameCamera = NewGO<GameCamera>(0, "gamecamera");
	
	//ウェポンのオブジェクトを作る。
	weapon = NewGO<Weapon>(0, "weapon");
	weapon->game = this;        //撃つ処理が、敵の一覧を見られるようにする。

	////敵を1、プレイヤーの前方に出す
	/*enemy = NewGO<Enemy>(0, "enemy");
	enemy->SetPosition(Vector3(0.0f, 0.0f, 500.0f));*/

	//敵を並べて出す。
	const Vector3 enemyPos[enemyNum] = {
	{ 2400.0f,   0.0f, -2500.0f },{ -2000.0f,   0.0f, -2300.0f },
	{ 2000.0f, 400.0f, -1110.0f },{ 2780.0f, 400.0f,  -930.0f },
	{ -2740.0f, 400.0f, -1230.0f },{ -2800.0f, 400.0f,  -590.0f },
	{ 1520.0f, 400.0f,   750.0f },{ 2180.0f, 400.0f,   220.0f },{ 2490.0f, 400.0f, 650.0f },
	{ -1540.0f, 400.0f,   360.0f },{ -1840.0f, 400.0f,   -30.0f },{ -2350.0f, 400.0f,  60.0f },
	{ 2260.0f, 650.0f,  2720.0f },{ 2680.0f, 650.0f,  2050.0f },
	{ 2030.0f, 650.0f,  2500.0f },{ 2140.0f, 650.0f,  1650.0f },
	{ -2030.0f, 650.0f,  2150.0f },{ -2570.0f, 650.0f,  1830.0f },
	{ -2200.0f, 650.0f,  1800.0f },{ -2370.0f, 650.0f,  1990.0f },
	{ -580.0f, 150.0f,  -690.0f },{ 80.0f, 150.0f,    90.0f },
	{ 650.0f, 150.0f,  -650.0f },{ 160.0f, 150.0f,  -650.0f },{ 500.0f, 150.0f, -50.0f },
	{ 360.0f, 650.0f,  2050.0f },{ -480.0f, 650.0f,  2200.0f },
	{ -190.0f, 650.0f,  2150.0f },{ -730.0f, 650.0f,  1980.0f },{ 820.0f, 650.0f, 2060.0f },
	{ 400.0f, 0.0f, -2700.0f },   //重量型ボス1(起動前はスタート地点の横)。
	{ -400.0f, 0.0f, -2700.0f },   //重量型ボス2(スタート地点の反対側)。
	};
	for (int i = 0; i < enemyNum; i++) {
		enemy[i] = NewGO<Enemy>(0, "enemy");
		enemy[i]->SetPosition(enemyPos[i]);
		enemy[i]->SetGame(this);
	}

	//遠距離型にする敵(番号は好きに変えてOK)。
	const int rangedIndex[4] = { 3, 9, 15, 23 };
	for (int i = 0; i < 4; i++) {
		enemy[rangedIndex[i]]->SetType(Enemy::enEnemyType_Ranged);
	}

	//最後のbossNum体を重量型ボスにして、エメラルドを集めるまで休止させる。
	for (int i = enemyNum - bossNum; i < enemyNum; i++) {
		enemy[i]->SetType(Enemy::enEnemyType_Heavy);
		enemy[i]->SetDormant(true);
	}

	//エメラルドのオブジェクトを作る。
	const Vector3 emeraldPos[10] = {
	{ 1700.0f,  130.0f, -2500.0f },
	{ -1700.0f, 130.0f, -2500.0f },
	{ 2350.0f,  530.0f,  -950.0f },
	{ -2350.0f, 530.0f,  -950.0f },
	{ 2050.0f,  530.0f,   650.0f },
	{ -2050.0f, 530.0f,   650.0f },
	{ 2350.0f,  780.0f,  2300.0f },
	{ -2350.0f, 780.0f,  2300.0f },
	{ 0.0f, 320.0f,  -300.0f },
	{ 0.0f, 780.0f,  2450.0f },
	};
	for (int i = 0; i < 10; i++) {
		emerald[i] = NewGO<Emerald>(0, "emerald");
		emerald[i]->position = emeraldPos[i];
	}

	//for (int i = 0; i < 10; i++) {
	//	emerald[i] = NewGO<Emerald>(0, "emerald");
	//	//仮の配置。x方向に100ずつずらして一列に並べる。
	//	emerald[i]->position = Vector3(500.0f - 100.0f * i, 150.0f, -200.0f);
	//}

	//背景のオブジェクトを作る。
	backGround = NewGO<BackGround>(0);

	//照準を読み込む。
	spriteRender.Init("Assets/sprite/crosshair.dds", 64.0f, 64.0f);

	//脱出地点を指す矢印を読み込む。
	arrowSpriteRender.Init("Assets/sprite/escape_arrow.DDS", 128.0f, 128.0f);
	arrowSpriteRender.SetPosition(Vector3(0.0f, 380.0f, 0.0f));

	//壊れた壁を読み込む(重量型を倒すまでは描かない)。
	brokenWallRender.Init("Assets/stage/EmeraldHunt_BrokenWall.tkm");
	brokenWallRender.Update();

	hpFrameSprite.Init("Assets/sprite/ui_hp_frame.DDS", 640.0f, 96.0f);
	hpFrameSprite.SetPosition(Vector3(-620.0f, 472.0f, 0.0f));
	hpFrameSprite.Update();

	hpTrackSprite.Init("Assets/sprite/ui_hp_track.DDS", 470.0f, 36.0f);
	hpTrackSprite.SetPivot(Vector2(0.0f, 0.5f));      //左端を基準にする
	hpTrackSprite.SetPosition(Vector3(-790.0f, 472.0f, 0.0f));
	hpTrackSprite.Update();

	hpBarSprite.Init("Assets/sprite/ui_hp_bar.DDS", 470.0f, 36.0f);
	hpBarSprite.SetPivot(Vector2(0.0f, 0.5f));
	hpBarSprite.SetPosition(Vector3(-790.0f, 472.0f, 0.0f));

	emeraldFrameSprite.Init("Assets/sprite/ui_emerald_frame.DDS", 520.0f, 96.0f);
	emeraldFrameSprite.SetPosition(Vector3(680.0f, 472.0f, 0.0f));
	emeraldFrameSprite.Update();

	timeFrameSprite.Init("Assets/sprite/ui_time_frame.DDS", 520.0f, 80.0f);
	timeFrameSprite.SetPosition(Vector3(680.0f, 374.0f, 0.0f));
	timeFrameSprite.Update();

	//ボスを倒すまでの案内文。
	bossFontRender.SetText(L"\u30DC\u30B9\u3092\u5012\u305B");   //「ボスを倒せ」
	bossFontRender.SetPosition(Vector3(-120.0f, 300.0f, 0.0f));
	bossFontRender.SetColor(Vector4(1.0f, 0.3f, 0.3f, 1.0f));

	g_soundEngine->ResistWaveFileBank(0, "Assets/sound/inGame.wav");
	g_soundEngine->ResistWaveFileBank(2, "Assets/sound/escapeBgm.wav");
	g_soundEngine->ResistWaveFileBank(10, "Assets/sound/Wall_Break_se.wav");   //壁が壊れる音
	inGamebgm = NewGO<SoundSource>(0);
	inGamebgm->Init(0);
	inGamebgm->Play(true);
}

Game::~Game()
{
	//プレイヤーを削除する。
	DeleteGO(player);
	//ゲームカメラを削除する。
	DeleteGO(gameCamera);
	//背景を削除する。
	DeleteGO(backGround);
	//BGMを削除する。
	if (inGamebgm != nullptr) {
		DeleteGO(inGamebgm);
	}
	if (escapeBgm != nullptr) {
		DeleteGO(escapeBgm);
	}
	//ウェポンを削除する。
	DeleteGO(weapon);

	/*Enemy* e = FindGO<Enemy>("enemy");
	if (e != nullptr) {
		DeleteGO(e);
	}*/

	for (int i = 0; i < enemyNum; i++) {
		DeleteGO(enemy[i]);
	}

	//エメラルドを削除する。
	for (int i = 0; i < 10; i++) {
		DeleteGO(emerald[i]);
	}
}

bool Game::Start()
{
	return true;
}

void Game::Update()
{
	//エメラルドを10個集めたら、倒した敵を復活させる(1回だけ)。
	if (player->emeraldCount >= totalEmerald && enemiesRevived == false) {
		enemiesRevived = true;
		bossMessageTimer = 3.0f;    //「ボスを倒せ」を3秒だけ表示する。

		//探索のBGMを止めて、脱出のBGMに切り替える。
		DeleteGO(inGamebgm);
		inGamebgm = nullptr;
		escapeBgm = NewGO<SoundSource>(0);
		escapeBgm->Init(2);
		escapeBgm->Play(true);

		//ボスを起動して、脱出地点の真ん中の左右に配置する。
		Vector3 centerPos = (escapeAreaMin + escapeAreaMax) * 0.5f;
		centerPos.y = 0.0f;
		const float bossOffsetX[bossNum] = { -150.0f, 150.0f };
		for (int b = 0; b < bossNum; b++) {
			Vector3 bossPos = centerPos;
			bossPos.x += bossOffsetX[b];
			enemy[enemyNum - bossNum + b]->Activate(bossPos);
		}

		for (int i = 0; i < enemyNum; i++) {
			if (enemy[i]->IsDead()) {
				enemy[i]->Revive();
			}
		}
	}

	//「ボスを倒せ」の表示時間を減らす。
	if (bossMessageTimer > 0.0f) {
		bossMessageTimer -= g_gameTime->GetFrameDeltaTime();
	}

	//エメラルドを10個集めたら、残り時間を減らす。
	if (player->emeraldCount >= totalEmerald) {
		remainingTime -= g_gameTime->GetFrameDeltaTime();
	}

	//ゲームオーバー条件：HPが0以下、または時間切れ。
	if (player->hp <= 0 || remainingTime <= 0.0f) {
		NewGO<GameOver>(0, "gameOver");
		//自身を削除する。
		DeleteGO(this);
		return;
	}

	//壊れた壁に着いたか調べる。
	const Vector3& pos = player->position;
	bool inEscapeArea =
		pos.x >= goalAreaMin.x && pos.x <= goalAreaMax.x &&
		pos.y >= goalAreaMin.y && pos.y <= goalAreaMax.y &&
		pos.z >= goalAreaMin.z && pos.z <= goalAreaMax.z;

	//ボスを全て倒したか調べる。
	bossesDead = true;
	for (int i = enemyNum - bossNum; i < enemyNum; i++) {
		if (!enemy[i]->IsDead()) {
			bossesDead = false;
		}
	}

	//エメラルドを10個集めて、ボスを全て倒したら、壁を壊す(1回だけ)。
	if (player->emeraldCount >= totalEmerald && bossesDead && brokenWallShown == false) {
		brokenWallShown = true;

		//壁が崩れる音を鳴らす(1回だけ)。
		SoundSource* se = NewGO<SoundSource>(0);
		se->Init(10);
		se->SetVolume(5.0f);
		se->Play(false);
	}

	//クリア条件：エメラルドを10個集めていて、ボスを全て倒していて、かつ脱出エリアの中にいる。
	if (player->emeraldCount >= totalEmerald && bossesDead && inEscapeArea) {
		NewGO<GameClear>(0, "gameClear");
		//自身を削除する。
		DeleteGO(this);
		return;
	}

	g_renderingEngine->DisableRaytracing();

	spriteRender.Update();

	//エメラルドを10個集めたら、脱出地点を指す矢印を更新する。
	if (player->emeraldCount >= totalEmerald) {
		//Vector3 toEscape = (escapeAreaMin + escapeAreaMax) * 0.5f - player->position;
		Vector3 toEscape = (goalAreaMin + goalAreaMax) * 0.5f - player->position;
		toEscape.y = 0.0f;
		Vector3 forward = g_camera3D->GetForward();
		forward.y = 0.0f;

		//正面から見て、脱出地点が右にずれているほど+の角度になる。
		float angle = atan2f(toEscape.Dot(g_camera3D->GetRight()), toEscape.Dot(forward));
		Quaternion rot;
		rot.SetRotationDeg(Vector3::AxisZ, -angle * 57.29578f);
		arrowSpriteRender.SetRotation(rot);
		arrowSpriteRender.Update();
	}

	//wchar_t text[128]; //座標を表示
	//swprintf_s(
	//	text,
	//	L" %.1f, %.1f, %.1f",
	//	player->position.x,
	//	player->position.y,
	//	player->position.z
	//);
	//fontRender.SetText(text);
	//fontRender.SetPosition({ -950.0f,200.0f,0.0f });
	//fontRender.SetColor(g_vec4White);

	//wchar_t timeText[64]; //制限時間表示
	//swprintf_s(timeText, L"TIME: %d", (int)remainingTime);
	//timeFontRender.SetText(timeText);
	//timeFontRender.SetPosition({ 600.0f, 450.0f, 0.0f });
	//timeFontRender.SetColor(g_vec4White);

	//制限時間(枠に「TIME」があるので数字だけ)
	wchar_t timeText[64];
	swprintf_s(timeText, L"%d", (int)remainingTime);
	timeFontRender.SetText(timeText);
	timeFontRender.SetPosition({ 780.0f, 395.0f, 0.0f });
	timeFontRender.SetColor(g_vec4White);

	//エメラルド(枠に「EMERALD」があるので数字だけ)
	wchar_t emeraldText[64];
	swprintf_s(emeraldText, L"%d / %d", player->emeraldCount, totalEmerald);
	emeraldFontRender.SetText(emeraldText);
	emeraldFontRender.SetPosition({ 760.0f, 494.0f, 0.0f });
	emeraldFontRender.SetColor(g_vec4White);

	//HPバー(HPの割合に合わせて横に縮める)
	float hpRate = (float)player->hp / (float)player->maxHp;
	if (hpRate < 0.001f) hpRate = 0.001f;
	if (hpRate > 1.0f)   hpRate = 1.0f;
	hpBarSprite.SetScale(Vector3(hpRate, 1.0f, 1.0f));
	hpBarSprite.Update();
}

void Game::Render(RenderContext& rc)
{
	spriteRender.Draw(rc);
	fontRender.Draw(rc);

	//HP(下地→バー→枠の順に描く)
	hpTrackSprite.Draw(rc);
	hpBarSprite.Draw(rc);
	hpFrameSprite.Draw(rc);

	//エメラルド
	emeraldFrameSprite.Draw(rc);
	emeraldFontRender.Draw(rc);

	//hpFontRender.Draw(rc);
	//emeraldFontRender.Draw(rc);
	
	//エメラルドを10個集めたら、制限時間を表示する。
	/*if (player->emeraldCount >= totalEmerald) {
		timeFontRender.Draw(rc);
	}

	if (player->emeraldCount >= totalEmerald) {
		timeFontRender.Draw(rc);
		arrowSpriteRender.Draw(rc);
		escapeRingRender.Draw(rc);
	}*/

	//10個集めたら、時間・矢印・リングを出す。
	if (player->emeraldCount >= totalEmerald) {
		timeFrameSprite.Draw(rc);
		timeFontRender.Draw(rc);
		arrowSpriteRender.Draw(rc);
		if (bossMessageTimer > 0.0f) {
			bossFontRender.Draw(rc);    //3秒だけ案内を出す。
		}
	}

	 //壊れた壁(重量型を倒したら表示)
		if (brokenWallShown) {
			brokenWallRender.Draw(rc);
		}
}

bool Game::RayHitsWall(const Vector3& from, const Vector3& to, float& hitDistance) const
{
	//敵やプレイヤーは無視して、ステージだけに当たる線のコールバック。
	struct WallRayCallback : public btCollisionWorld::ClosestRayResultCallback
	{
		WallRayCallback(const btVector3& f, const btVector3& t)
			: btCollisionWorld::ClosestRayResultCallback(f, t) {}

		bool needsCollision(btBroadphaseProxy* proxy0) const override
		{
			const btCollisionObject* obj = static_cast<const btCollisionObject*>(proxy0->m_clientObject);
			if (obj->getUserIndex() == enCollisionAttr_Character) {
				return false;
			}
			return btCollisionWorld::ClosestRayResultCallback::needsCollision(proxy0);
		}
	};

	btVector3 start(from.x, from.y, from.z);
	btVector3 end(to.x, to.y, to.z);
	WallRayCallback cb(start, end);
	PhysicsWorld::GetInstance()->GetDynamicWorld()->rayTest(start, end, cb);
	if (!cb.hasHit()) {
		return false;
	}

	Vector3 diff = to - from;
	hitDistance = diff.Length() * cb.m_closestHitFraction;
	return true;
}