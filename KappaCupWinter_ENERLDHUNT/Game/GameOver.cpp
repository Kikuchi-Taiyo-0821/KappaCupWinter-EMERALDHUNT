#include "stdafx.h"
#include "GameOver.h"
#include "Title.h"

GameOver::GameOver()
{
	//ゲームオーバーの画像を読み込む
	spriteRender.Init("Assets/sprite/gameover1.dds", 1920.0f, 1200.0f);
	spriteRender.SetPosition(Vector3(0.0f, 32.0f, 0.0f));
}

GameOver::~GameOver()
{
	
}

void GameOver::Update()
{
	//spriteRenderの座標などを画面に反映
	spriteRender.Update();

	//Aボタンが押されたら
	if (g_pad[0]->IsTrigger(enButtonA))
	{
		//タイトルのオブジェクトを作る
		NewGO<Title>(0, "title");
		//自身を削除する
		DeleteGO(this);
	}
}

//描画処理。
void GameOver::Render(RenderContext& rc)
{
	spriteRender.Draw(rc);
}