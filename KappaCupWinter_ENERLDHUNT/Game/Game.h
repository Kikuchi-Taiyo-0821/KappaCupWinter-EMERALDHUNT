#pragma once
#include "Level3DRender/LevelRender.h"
#include "sound/SoundSource.h"

class Player;
class BackGround;
class GameCamera;
class GameOver;
class Weapon;
class Enemy;
class Emerald;

class Game : public IGameObject
{
public:
	Game();
	~Game();
	bool Start();
	void Update();
	void Render(RenderContext& rc);

	Player* player;
	BackGround* backGround;
	GameCamera* gameCamera;
	SoundSource* inGamebgm;
	SoundSource* escapeBgm = nullptr;
	Weapon* weapon;
	//Enemy* enemy;
	static const int enemyNum = 32;     //敵の数。
	static const int bossNum = 2;       //重量型ロボットの数。
	Enemy* enemy[enemyNum];
	Emerald* emerald[10];
	FontRender fontRender;              //座標表示用
	FontRender hpFontRender;            //HP表示用
	FontRender emeraldFontRender;       //集めたエメラルド表示用
	FontRender timeFontRender;          //制限時間表示用
	const int totalEmerald = 10;        //目標のエメラルドの数    
	SpriteRender spriteRender;
	SpriteRender arrowSpriteRender;     //脱出地点を指す矢印
	SpriteRender hpFrameSprite;         //HPの枠
	SpriteRender hpTrackSprite;         //HPバーの下地
	SpriteRender hpBarSprite;           //HPバー
	SpriteRender emeraldFrameSprite;    //エメラルドの枠
	SpriteRender timeFrameSprite;       //時間の枠
	ModelRender brokenWallRender;       //壊れた壁(重量型を倒したら出す)
	bool brokenWallShown = false;       //壊れた壁を出したか。
	Vector3 position;
	SkyCube* skyCube;
	bool enemiesRevived = false;    //敵を復活させたか。
	bool bossesDead = false;        //ボスを全て倒したか。
	float bossMessageTimer = 0.0f;  //「ボスを倒せ」を表示する時間(秒)。
	FontRender bossFontRender;      //「ボスを倒せ」の表示。
	float remainingTime = 61.0f;    //制限時間。

	//脱出エリア(箱の形)。minの各値は、maxの各値より小さくすること。
	Vector3 escapeAreaMin = Vector3(-250.0f, -100.0f, -3400.0f);   //x, y, zが一番小さい角。
	Vector3 escapeAreaMax = Vector3( 250.0f, 1000.0f, -2900.0f);      //x, y, zが一番大きい角。

	//クリア判定用の範囲(壊れた壁の手前。壁に着いたらクリア)。
	Vector3 goalAreaMin = Vector3(-250.0f, -100.0f, -3800.0f);
	Vector3 goalAreaMax = Vector3(250.0f, 1000.0f, -3650.0f);

	//線がステージ(壁・床)に当たるか調べる。当たったら、始点からの距離を返す。
	bool RayHitsWall(const Vector3& from, const Vector3& to, float& hitDistance) const;
};

