#include "stdafx.h"
#include "PlayerBullet.h"

PlayerBullet::PlayerBullet()
{
}

PlayerBullet::~PlayerBullet()
{
}

void PlayerBullet::Setup(const Vector3& start, const Vector3& direction, float distance)
{
    startPos = start;
    dir = direction;
    maxLength = distance;
    traveled = halfLength;      //弾の後ろが銃口に重なるように、半分だけ前に出しておく。

    //進む向きに合わせて回転させる(銃と同じ向きの決め方)。
    float yaw = atan2f(dir.x, dir.z);       //左右の向き。
    float pitch = asinf(dir.y);             //上下の向き。
    Quaternion qYaw, qPitch;
    qYaw.SetRotation(Vector3::AxisY, yaw);
    qPitch.SetRotation(Vector3::AxisX, -pitch);
    rotation.Multiply(qPitch, qYaw);
}

bool PlayerBullet::Start()
{
    modelRender.Init("Assets/modelData/player_bullet.tkm");
    modelRender.SetPosition(startPos + dir * traveled);
    modelRender.SetRotation(rotation);
    modelRender.Update();
    return true;
}

void PlayerBullet::Update()
{
    traveled += speed * g_gameTime->GetFrameDeltaTime();

    //当たる所まで来たら消える(弾の先が着いた時)。
    if (traveled + halfLength >= maxLength) {
        DeleteGO(this);
        return;
    }

    modelRender.SetPosition(startPos + dir * traveled);
    modelRender.Update();
}

void PlayerBullet::Render(RenderContext& rc)
{
    modelRender.Draw(rc);
}
