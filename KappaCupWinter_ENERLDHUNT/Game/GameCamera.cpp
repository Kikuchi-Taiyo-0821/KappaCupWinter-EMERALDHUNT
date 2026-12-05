#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"

GameCamera::GameCamera()
{
}


GameCamera::~GameCamera()
{
}

bool GameCamera::Start()
{
	//最初はz+方向を向く
	m_lookDir.Set(0.0f, 0.0f, 1.0f);
	//プレイヤーを探す
	m_player = FindGO<Player>("player");

	//FPSは近くのものが見えるから、ニアクリップは小さめに
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(50000.0f);
	return true;

	
	//プレイヤーのインスタンスを探す。
	m_player = FindGO<Player>("player");

	//カメラのニアクリップとファークリップを設定する。
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(50000.0f);

	return true;
}
void GameCamera::Update()
{
    //視点(カメラの位置)はプレイヤーの目の高さ。

    Vector3 pos = m_player->position;
    pos.y += 150.0f;    //※モデルの身長に合わせて調整。

    Vector3 lookDirOld = m_lookDir;

    //パッドの入力で視線を回す。
    float x = g_pad[0]->GetRStickXF();
    float y = g_pad[0]->GetRStickYF();

    //Y軸周りの回転(左右を見る)。
    Quaternion qRot;
    qRot.SetRotationDeg(Vector3::AxisY, 1.7f * x);
    qRot.Apply(m_lookDir);

    //X軸周りの回転(上下を見る)。
    Vector3 axisX;
    axisX.Cross(Vector3::AxisY, m_lookDir);
    axisX.Normalize();
    qRot.SetRotationDeg(axisX, -1.7f * y);  //スティック上で上を向く。逆なら符号を外す。
    qRot.Apply(m_lookDir);

    //上下の回転の上限をチェック(真上・真下を向きすぎないように)。
    m_lookDir.Normalize();
    if (m_lookDir.y > 0.9f || m_lookDir.y < -0.9f) {
        m_lookDir = lookDirOld;
    }

    //注視点 = 視点 + 視線方向。
    Vector3 target = pos + m_lookDir * 100.0f;

    g_camera3D->SetPosition(pos);
    g_camera3D->SetTarget(target);
    g_camera3D->Update();
}