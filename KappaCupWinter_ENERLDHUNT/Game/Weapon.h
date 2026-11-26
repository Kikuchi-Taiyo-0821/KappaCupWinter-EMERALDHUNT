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
	GameCamera* gameCamera = nullptr;
	Game* game = nullptr;       //敵の一覧を持っているゲーム本体。

	float fireTimer = 0.0f;             //連射の間隔用。
	const float fireInterval = 0.2f;    //0.2秒に1発。
	const float range = 5000.0f;        //射程。
	const int damage = 1;               //1発のダメージ。

	//射撃(キーボード用)
	bool prevShootKey = false;

	//カメラから見たモデルの位置
	Vector3 m_offset = Vector3(6.0f, -44.0f, 74.0f);
	float m_tiltDeg = -84.0f;
	float m_yawDeg = 0.0f;
};

