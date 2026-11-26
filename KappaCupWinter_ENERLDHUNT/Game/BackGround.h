#pragma once
class BackGround : public IGameObject
{
public:
	BackGround();
	~BackGround();

	void Render(RenderContext& rc);

	ModelRender modelRender;
	ModelRender collisionModel;             //当たり判定用(描画しない)
	PhysicsStaticObject physicsStaticObject;
};

