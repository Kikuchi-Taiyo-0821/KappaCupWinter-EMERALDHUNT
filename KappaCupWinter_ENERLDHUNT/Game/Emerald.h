#pragma once
class Player;
class Emerald : public IGameObject
{
public:
	Emerald();
	~Emerald();

	bool Start();
	void Update();
	void Render(RenderContext& rc);

	ModelRender modelRender;
	Vector3 position;
	Quaternion rotation;
	Player* player = nullptr;
	float rotationDeg = 0.0f;       //くるくる回す角度。
	float pickupRadius = 180.0f;    //この距離まで近づいたら拾える。
	bool collected = false;         //拾われたか。
};

