#pragma once
class GameCamera;
class Game;
class Player;
class PlayerBullet;
class Weapon : public IGameObject
{
public:
	Weapon();
	~Weapon();
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	void Shoot();                       //撃つ。
	void StartReload();                 //リロードを始める。

	ModelRender modelRender;
	SpriteRender flashSprite;           //マズルフラッシュ
	GameCamera* gameCamera = nullptr;
	Game* game = nullptr;       //敵の一覧を持っているゲーム本体。

	float fireTimer = 0.0f;             //連射の間隔用。
	float flashTimer = 0.0f;            //表示している残り時間
	const float flashTime = 0.06f;      //光っている時間(秒)
	const float fireInterval = 0.2f;    //0.2秒に1発。
	const float range = 1500.0f;        //射程。
	const int damage = 1;               //1発のダメージ。

	//リロード用。
	FontRender ammoFont;                //残弾数の表示。
	SpriteRender infinitySprite;        //残弾数の「∞」(フォントがないから画像で出す)。
	SpriteRender ammoFrameSprite;       //銃のUIの枠(銃のシルエット入り)。
	const int maxAmmo = 15;             //弾倉の弾数(10～20で調整)。
	int ammo = maxAmmo;                 //残りの弾数。
	const float reloadTime = 2.5f;      //リロードにかかる時間(秒)。
	bool isReloading = false;           //リロード中か。
	float reloadTimer = 0.0f;           //リロードの残り時間。
	bool prevReloadKey = false;         //Rキーを押した瞬間を調べる用。

	//射撃(キーボード用)
	bool prevShootKey = false;

	//カメラから見たモデルの位置
	//Vector3 m_offset = Vector3(6.0f, -44.0f, 74.0f);
	Vector3 m_offset = Vector3(15.0f, -20.0f, 0.0f);
	float m_tiltDeg = 0.0f;
	float m_yawDeg = 0.0f;

	//銃の揺れ・反動用。
	Player* player = nullptr;
	float bobTimer = 0.0f;               //揺れの時間。
	float bobBlend = 0.0f;               //どれだけ揺らすか(0～1、なめらかに変える)。
	float recoil = 0.0f;                 //反動の強さ(撃った瞬間1.0、すぐ0に戻る)。
	const float recoilTime = 0.12f;     //反動が戻るまでの時間(秒)。

	Vector3 flashPos = Vector3(280.0f, -146.0f, 0.0f);  //画面上の位置(銃口のあたり)
	Vector3 muzzlePos;                                  //銃口のワールド座標(毎フレーム更新)。
};

