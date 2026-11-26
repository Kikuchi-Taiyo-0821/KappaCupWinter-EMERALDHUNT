#include "stdafx.h"
#include "Player.h"
#include "GameCamera.h"

Player::Player()
{
	//開始地点の設定
	position = { 0.0f,0.0f,-2700.0f };

	//アニメーションクリップをロードする。
	animationClips[enAnimationClip_Idle].Load("Assets/animData/idle.tka");
	animationClips[enAnimationClip_Idle].SetLoopFlag(true);
	animationClips[enAnimationClip_Walk].Load("Assets/animData/walk.tka");
	animationClips[enAnimationClip_Walk].SetLoopFlag(true);
	animationClips[enAnimationClip_Jump].Load("Assets/animData/jump.tka");
	animationClips[enAnimationClip_Jump].SetLoopFlag(false);
	animationClips[enAnimationClip_run].Load("Assets/animData/run.tka");
	animationClips[enAnimationClip_run].SetLoopFlag(true);
	//ユニティちゃんのモデルを読み込む。
	modelRender.Init("Assets/modelData/unityChan.tkm", animationClips, enAnimationClip_Num, enModelUpAxisY);

	//キャラコンを初期化する。
	characterController.Init(25.0f, 75.0f, position);
}

Player::~Player()
{
}

bool Player::Start()
{
	//modelRender.Init("Assets/modelData/unityChan.tkm");
	return true;
}

void Player::Update()
{
	Move();
	Rotation();
	ManageState();
	PlayAnimation();
	modelRender.Update();
}

void Player::Move()
{
	moveSpeed.x = 0.0f;
	moveSpeed.z = 0.0f;

	Vector3 stickL;
	stickL.x = g_pad[0]->GetLStickXF();
	stickL.y = g_pad[0]->GetLStickYF();

	//カメラの視線方向から、前と右を求める。
	GameCamera* cam = FindGO<GameCamera>("gamecamera");
	Vector3 forward = cam->GetLookDir();

	forward.y = 0.0f;           //地面と水平にする。
	forward.Normalize();

	Vector3 right;
	right.Cross(Vector3::AxisY, forward);   //右方向。
	right.Normalize();

	right *= stickL.x * 550.0f;
	forward *= stickL.y * 550.0f;
	moveSpeed += right + forward;

	if (g_pad[0]->IsTrigger(enButtonB))
	{
		dashState = !dashState;
	}

	if (dashState)
	{
		//ダッシュ時の移動速度
		moveSpeed.x *= 1.3f;
		moveSpeed.z *= 1.3f;
	}

	//地面に付いていたら。
	if (characterController.IsOnGround())
	{
		//重力を無くす。
		moveSpeed.y = 0.0f;
		//Aボタンが押されたら。
		if (g_pad[0]->IsTrigger(enButtonA))
		{
			//ジャンプさせる。
			moveSpeed.y = 240.0f;
		}
	}
	//地面に付いていなかったら。
	else
	{
		//重力を発生させる。
		moveSpeed.y -= 6.0f;
	}

	//y座標が-10.0以下になったら
	if (position.y <= -500.0f)
	{
		//開始地点に戻す						
		position = { 0.0f,0.0f,-2700.0f };

		characterController.SetPosition(position);
	}

	//キャラクターコントローラーを使って座標を移動させる。
	position = characterController.Execute(moveSpeed, 1.0f / 60.0f);

	//絵描きさんに座標を教える。
	modelRender.SetPosition(position);
}

void Player::Rotation()
{
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		rotation.SetRotationYFromDirectionXZ(moveSpeed);
		modelRender.SetRotation(rotation);
	}
}

void Player::ManageState()
{
	if (characterController.IsOnGround() == false)
	{
		playerState = 1;
		return;
	}
	if ((fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f) && dashState == true)
	{
		playerState = 3;
	}
	else if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		playerState = 2;
	}
	else
	{
		playerState = 0;
	}

}

void Player::Damage(int damage)
{
	hp -= damage;
}

void Player::PlayAnimation()
{
	switch (playerState) {
	case 0:
		modelRender.PlayAnimation(enAnimationClip_Idle);
		break;
	case 1:
		modelRender.PlayAnimation(enAnimationClip_Jump);
		break;
	case 2:
		modelRender.PlayAnimation(enAnimationClip_Walk);
		break;
	case 3:
		modelRender.PlayAnimation(enAnimationClip_run);
		break;
	}
}

void Player::Render(RenderContext& rc)
{
	//FPS視点だから、プレイヤー自身のモデルは描画しない。
	//modelRender.Draw(rc);
}
