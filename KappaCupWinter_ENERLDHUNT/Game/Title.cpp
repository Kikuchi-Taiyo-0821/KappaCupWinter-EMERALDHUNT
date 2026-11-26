#include "stdafx.h"
#include "Title.h"
#include "Game.h"

Title::Title()
{
	//タイトル画像の指定
	spriteRender.Init("Assets/sprite/title1.dds", 1920.0f, 1200.f);
	spriteRender.SetPosition(Vector3(0.0f, 32.0f, 0.0f));
}

Title::~Title()
{

}

void Title::Update()
{
	//spriteRenderの座標などを画面に反映
	spriteRender.Update();

	//Aボタンを押すとゲーム画面に遷移
	if (g_pad[0]->IsTrigger(enButtonA))
	{
		NewGO<Game>(0, "game");
		DeleteGO(this);
	}
}

void Title::Render(RenderContext& rc)
{
	spriteRender.Draw(rc);
}