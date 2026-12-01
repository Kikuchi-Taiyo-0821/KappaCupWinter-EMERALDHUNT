#include "stdafx.h"
#include "Weapon.h"
#include "GameCamera.h"
#include "Enemy.h"
#include "Game.h"
#include "sound/SoundEngine.h"
#include "sound/SoundSource.h"

Weapon::Weapon()
{
    modelRender.Init("Assets/modelData/gun2.tkm");
    gameCamera = FindGO<GameCamera>("gamecamera");

    //銃声を登録する(1回だけ)。
    g_soundEngine->ResistWaveFileBank(1, "Assets/sound/gunshot.wav");

    //ヒット音を登録する(1回だけ)。
    g_soundEngine->ResistWaveFileBank(3, "Assets/sound/hit.wav");

    //マズルフラッシュを登録する
    flashSprite.Init("Assets/sprite/muzzle_flash.DDS", 320.0f, 320.0f);
    flashSprite.SetPosition(flashPos);
}

Weapon::~Weapon()
{
}

bool Weapon::Start()
{
    return true;
}

void Weapon::Update()
{
    //発射の間隔を数える。
    if (fireTimer > 0.0f) {
        fireTimer -= g_gameTime->GetFrameDeltaTime();
    }
    ////トリガーを引いたら撃つ。
    //if (g_pad[0]->IsTrigger(enButtonRB2) && fireTimer <= 0.0f) {
    //    Shoot();
    //    fireTimer = fireInterval;
    //}

    if (flashTimer > 0.0f) {
        flashTimer -= g_gameTime->GetFrameDeltaTime();
    }

    //キーボード・マウスで撃つ(コントローラーがない時用)。
    bool shootKey = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0
        || (GetAsyncKeyState('F') & 0x8000) != 0;
    bool shootTrigger = shootKey && !prevShootKey;  //押した瞬間だけtrueになる。
    prevShootKey = shootKey;

    //トリガーを引いたら撃つ。
    if ((g_pad[0]->IsTrigger(enButtonRB2) || shootTrigger) && fireTimer <= 0.0f) {
        Shoot();
        fireTimer = fireInterval;

        flashTimer = flashTime;
        float sc = 0.8f + (rand() % 50) / 100.0f;                //0.8〜1.3倍
        Quaternion fr;
        fr.SetRotationDeg(Vector3::AxisZ, (float)(rand() % 360));
        flashSprite.SetScale(Vector3(sc, sc, 1.0f));
        flashSprite.SetRotation(fr);
        flashSprite.Update();

        SoundSource* se = NewGO<SoundSource>(0);
        se->Init(1);
        se->SetVolume(2.5f);
        se->Play(false);
    }

    Vector3 look = gameCamera->GetLookDir();

    //カメラの右と上のベクトルを求める。
    Vector3 right;
    right.Cross(Vector3::AxisY, look);
    right.Normalize();

    Vector3 up;
    up.Cross(look, right);
    up.Normalize();

    //カメラの位置から、右・上・前にずらした場所に置く。
    Vector3 pos = g_camera3D->GetPosition();
    pos += right * m_offset.x + up * m_offset.y + look * m_offset.z;

    //カメラの向きに合わせて回転させる。
    float yaw = atan2f(look.x, look.z);     //左右の向き。
    float pitch = asinf(look.y);            //上下の向き。

    Quaternion qYaw, qPitch, qTilt, qLocalYaw, qLocal, qTmp, qRot;
    qYaw.SetRotation(Vector3::AxisY, yaw);
    qPitch.SetRotation(Vector3::AxisX, -pitch);
    qTilt.SetRotationDeg(Vector3::AxisX, m_tiltDeg);
    qLocalYaw.SetRotationDeg(Vector3::AxisY, m_yawDeg);
    qLocal.Multiply(qTilt, qLocalYaw);      //順番が合わなければ入れ替える。
    qTmp.Multiply(qLocal, qPitch);
    qRot.Multiply(qTmp, qYaw);

    modelRender.SetPosition(pos);
    modelRender.SetRotation(qRot);
    modelRender.Update();
}

void Weapon::Shoot()
{
    if (game == nullptr) {
        return;
    }

    //線の始点と方向。
    Vector3 origin = g_camera3D->GetPosition();
    Vector3 dir = gameCamera->GetLookDir();

    Enemy* hitEnemy = nullptr;
    float hitDist = range;

    //全ての敵について、線が当たるか調べる。
    for (int i = 0; i < Game::enemyNum; i++) {
        Enemy* enemy = game->enemy[i];
        if (enemy == nullptr || enemy->IsDead()) {
            continue;
        }

        //敵の体の中心(足元から少し上)と、当たり判定の半径。
        Vector3 center = enemy->GetPosition();
        center.y += 80.0f;
        const float radius = 50.0f;

        //視線方向に、どれだけ進んだ所が敵に一番近いか。
        Vector3 toCenter = center - origin;
        float t = toCenter.Dot(dir);
        if (t < 0.0f || t > hitDist) {
            continue;   //後ろにいる、射程外、またはもっと近くの敵に当たっている。
        }

        //線上の一番近い点と、敵の中心との距離。
        Vector3 closest = origin + dir * t;
        Vector3 diff = center - closest;
        if (diff.Length() < radius) {
            hitDist = t;
            hitEnemy = enemy;
        }
    }

    //一番近くで当たった敵にだけ、ダメージを与える。
    if (hitEnemy != nullptr) {
        hitEnemy->Damage(damage);
    }

    //ヒット音を鳴らす。
    SoundSource* hitSe = NewGO<SoundSource>(0);
    hitSe->Init(3);
    hitSe->SetVolume(2.5f);
    hitSe->Play(false);
}

void Weapon::Render(RenderContext & rc)
{
        modelRender.Draw(rc);
        if (flashTimer > 0.0f) {
            flashSprite.Draw(rc);
        }
}
