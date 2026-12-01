#pragma once
class GameCamera;
class Game;
class Weapon : public IGameObject
{
public:
	Weapon();
	~Weapon();
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	void Shoot();                       //撃つ。

	ModelRender modelRender;
	SpriteRender flashSprite;           //マズルフラッシュ
	GameCamera* gameCamera = nullptr;
	Game* game = nullptr;       //敵の一覧を持っているゲーム本体。

	float fireTimer = 0.0f;             //連射の間隔用。
	float flashTimer = 0.0f;            //表示している残り時間
	const float flashTime = 0.06f;      //光っている時間(秒)
	const float fireInterval = 0.2f;    //0.2秒に1発。
	const float range = 5000.0f;        //射程。
	const int damage = 1;               //1発のダメージ。

	//射撃(キーボード用)
	bool prevShootKey = false;

	//カメラから見たモデルの位置
	//Vector3 m_offset = Vector3(6.0f, -44.0f, 74.0f);
	Vector3 m_offset = Vector3(15.0f, -20.0f, 0.0f);
	float m_tiltDeg = 0.0f;
	float m_yawDeg = 0.0f;

	Vector3 flashPos = Vector3(280.0f, -146.0f, 0.0f);  //画面上の位置(銃口のあたり)
};

