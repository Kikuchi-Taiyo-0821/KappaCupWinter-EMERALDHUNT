#include "stdafx.h"
#include "BackGround.h"

BackGround::BackGround()
{
	//コメントアウトする。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();

	//見た目用
	modelRender.Init("Assets/stage/EmeraldHunt_Stage.tkm");
	modelRender.Update();

	//当たり判定用(Render では描画しない)
	collisionModel.Init("Assets/stage/EmeraldHunt_Stage_Collision.tkm");
	collisionModel.Update();
	physicsStaticObject.CreateFromModel(collisionModel.GetModel(),
	collisionModel.GetModel().GetWorldMatrix());
}

BackGround::~BackGround()
{
}

void BackGround::Render(RenderContext& rc)
{
	modelRender.Draw(rc);
}