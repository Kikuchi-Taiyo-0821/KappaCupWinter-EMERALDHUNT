#pragma once
class Player;
class GameCamera : public IGameObject
{
public:
	GameCamera();
	~GameCamera();
	bool Start();
	void Update();

	//視点方向を取得
	const Vector3& GetLookDir() const { return m_lookDir; }
	/////////////////////////////////////
	//メンバ変数
	/////////////////////////////////////
	Player* m_player;	//プレイヤー。
	Vector3 m_lookDir;	//視点方向
};

