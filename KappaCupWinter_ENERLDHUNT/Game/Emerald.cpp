#include "stdafx.h"
#include "Emerald.h"
#include "Player.h"
#include "sound/SoundEngine.h"
#include "sound/SoundSource.h"

Emerald::Emerald()
{
	modelRender.Init("Assets/stage/Emerald.tkm");
}

Emerald::~Emerald()
{

}

bool Emerald::Start()
{
	player = FindGO<Player>("player");

	//取得音を登録する(最初の1個だけ)。
	static bool registered = false;
	if (registered == false) {
		g_soundEngine->ResistWaveFileBank(4, "Assets/sound/emerald.wav");
		registered = true;
	}

	return true;
}

void Emerald::Update()
{
	//拾われたあとは何もしない。
	if (collected || player == nullptr)
	{
		return;
	}

	//くるくる回す。
	rotationDeg += 1.0f;
	rotation.SetRotationDeg(Vector3::AxisY, rotationDeg);

	//プレイヤーの体の中心との距離を調べる。
	Vector3 playerCenter = player->position;
	playerCenter.y += 150.0f;
	Vector3 diff = playerCenter - position;
	if (diff.Length() < pickupRadius) {
		collected = true;
		player->emeraldCount++;

		//取得音を鳴らす。
		SoundSource* se = NewGO<SoundSource>(0);
		se->Init(4);
		se->SetVolume(1.5f);
		se->Play(false);

		//確認用。あとで画面の表示に置き換える。
		char buf[64];
		sprintf_s(buf, "emerald=%d/10\n", player->emeraldCount);
		OutputDebugStringA(buf);
	}

	modelRender.SetPosition(position);
	modelRender.SetRotation(rotation);
	modelRender.Update();
}

void Emerald::Render(RenderContext& rc)
{
	//拾われたら表示しない。
	if (collected) {
		return;
	}
	modelRender.Draw(rc);
}