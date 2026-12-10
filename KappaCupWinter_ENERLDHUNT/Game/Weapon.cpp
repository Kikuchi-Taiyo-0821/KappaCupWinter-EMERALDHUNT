#include "stdafx.h"
#include "Weapon.h"
#include "GameCamera.h"
#include "Enemy.h"
#include "Game.h"
#include "Player.h"
#include "PlayerBullet.h"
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
    flashSprite.Init("Assets/sprite/muzzle_flash.DDS", 400.0f, 400.0f);
    flashSprite.SetPosition(flashPos);

    //銃のUI(枠・∞)を登録する。
    ammoFrameSprite.Init("Assets/sprite/ui_ammo_frame.DDS", 460.0f, 132.0f);
    ammoFrameSprite.SetPosition(Vector3(710.0f, -462.0f, 0.0f));
    ammoFrameSprite.Update();
    infinitySprite.Init("Assets/sprite/ui_ammo_infinity.DDS", 60.0f, 30.0f);
    infinitySprite.SetPosition(Vector3(786.0f, -495.0f, 0.0f));
    infinitySprite.Update();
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

    if (flashTimer > 0.0f) {
        flashTimer -= g_gameTime->GetFrameDeltaTime();
    }

    //キーボード・マウスで撃つ(コントローラーがない時用)。
    bool shootKey = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0
        || (GetAsyncKeyState('F') & 0x8000) != 0;
    bool shootTrigger = shootKey && !prevShootKey;    //押した瞬間だけtrueになる。
    prevShootKey = shootKey;

    bool reloadKey = (GetAsyncKeyState('R') & 0x8000) != 0;
    bool reloadTrigger = reloadKey && !prevReloadKey; //押した瞬間だけtrueになる。
    prevReloadKey = reloadKey;
    if (isReloading) {
        reloadTimer -= g_gameTime->GetFrameDeltaTime();
        if (reloadTimer <= 0.0f) {
            //リロード完了。
            isReloading = false;
            ammo = maxAmmo;
        }
    }
    else if ((g_pad[0]->IsTrigger(enButtonX) || reloadTrigger) && ammo < maxAmmo) {
        StartReload();     //弾が減っていれば、いつでもリロードできる。
    }

    //トリガーを引いたら撃つ。
    if ((g_pad[0]->IsTrigger(enButtonRB2) || shootTrigger) && fireTimer <= 0.0f && !isReloading && ammo > 0) {
        Shoot();
        fireTimer = fireInterval;

        flashTimer = flashTime;
        recoil = 1.0f;         //反動を起こす。
        ammo--;
        if (ammo <= 0) {
            StartReload();     //弾が切れたら、自動でリロード。
        }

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

    //---- 歩き・ダッシュで銃を揺らす ----
    if (player == nullptr) {
        player = FindGO<Player>("player");
    }
    float bobTarget = 0.0f;     //揺らす強さの目標。
    float bobSpeed = 0.0f;      //揺れる速さ。
    float bobAmpX = 0.0f;       //左右の揺れ幅。
    float bobAmpY = 0.0f;       //上下の揺れ幅。
    if (player != nullptr) {
        if (player->playerState == 2) {         //歩き。
            bobTarget = 1.0f;
            bobSpeed = 9.0f;
            bobAmpX = 1.2f;
            bobAmpY = 1.0f;
        }
        else if (player->playerState == 3) {    //ダッシュ。
            bobTarget = 1.0f;
            bobSpeed = 13.0f;
            bobAmpX = 1.0f;
            bobAmpY = 1.0f;
        }
    }
    float dt = g_gameTime->GetFrameDeltaTime();
    //止まったりジャンプしたら、揺れをなめらかに弱める。
    bobBlend += (bobTarget - bobBlend) * min(1.0f, dt * 10.0f);
    if (bobTarget > 0.0f) {
        bobTimer += dt * bobSpeed;
    }
    float swayX = sinf(bobTimer) * bobAmpX * bobBlend;          //左右。
    float swayY = sinf(bobTimer * 2.0f) * bobAmpY * bobBlend;   //上下(足音の2倍の速さ)。

    //---- リロードの動き(銃を下げて傾け、また戻す) ----
    float reloadPose = 0.0f;     //0=いつもの位置、1=一番下げた位置。
    if (isReloading) {
        float p = 1.0f - reloadTimer / reloadTime;     //0→1。
        if (p < 0.2f) {
            reloadPose = p / 0.2f;                     //下げる。
        }
        else if (p > 0.8f) {
            reloadPose = (1.0f - p) / 0.2f;            //戻す。
        }
        else {
            reloadPose = 1.0f;                         //下げたまま。
        }
        reloadPose = reloadPose * reloadPose * (3.0f - 2.0f * reloadPose);  //なめらかに。
    }

    //---- 撃った時の反動 ----
    if (recoil > 0.0f) {
        recoil -= dt / recoilTime;
        if (recoil < 0.0f) {
            recoil = 0.0f;
        }
    }
    float kickBack = 5.0f * recoil;     //手前に引く距離。
    float kickUp = 1.0f * recoil;       //少し上がる。
    float kickDeg = -8.0f * recoil - 35.0f * reloadPose;     //銃口が跳ね上がる角度。上下が逆ならプラスにする。

    //カメラの位置から、右・上・前にずらした場所に置く。
    Vector3 pos = g_camera3D->GetPosition();
    pos += right * (m_offset.x + swayX) + up * (m_offset.y + swayY + kickUp - 14.0f * reloadPose) + look * (m_offset.z - kickBack);

    //カメラの向きに合わせて回転させる。
    float yaw = atan2f(look.x, look.z);     //左右の向き。
    float pitch = asinf(look.y);            //上下の向き。

    Quaternion qYaw, qPitch, qTilt, qLocalYaw, qLocal, qTmp, qRot;
    qYaw.SetRotation(Vector3::AxisY, yaw);
    qPitch.SetRotation(Vector3::AxisX, -pitch);
    //qTilt.SetRotationDeg(Vector3::AxisX, m_tiltDeg);
    qTilt.SetRotationDeg(Vector3::AxisX, m_tiltDeg + kickDeg);
    qLocalYaw.SetRotationDeg(Vector3::AxisY, m_yawDeg);
    qLocal.Multiply(qTilt, qLocalYaw);      //順番が合わなければ入れ替える。
    qTmp.Multiply(qLocal, qPitch);
    qRot.Multiply(qTmp, qYaw);

    //銃口のワールド位置を求める(銃モデルの銃口は、右4.3・上7.0・前65.8の所)。
    Vector3 muzzleLocal(4.25f, 6.96f, 65.8f);
    qRot.Apply(muzzleLocal);
    muzzlePos = pos + muzzleLocal;

    modelRender.SetPosition(pos);
    modelRender.SetRotation(qRot);
    modelRender.Update();

    //残弾数の表示(枠の右側。上に大きく今の弾数、下に∞)。
    wchar_t ammoText[32];
    if (isReloading) {
        swprintf_s(ammoText, L"RELOAD");
        ammoFont.SetScale(0.8f);
        ammoFont.SetPosition(Vector3(742.0f, -425.0f, 0.0f));
    }
    else {
        swprintf_s(ammoText, L"%d", ammo);
        ammoFont.SetScale(1.6f);
        ammoFont.SetPosition(Vector3(742.0f, -405.0f, 0.0f));
    }
    ammoFont.SetText(ammoText);
    if (isReloading) {
        ammoFont.SetColor(Vector4(1.0f, 0.9f, 0.3f, 1.0f));         //リロード中は黄色。
    }
    else if (ammo <= 3) {
        ammoFont.SetColor(Vector4(1.0f, 0.3f, 0.3f, 1.0f));         //残りが少ないと赤。
    }
    else {
        ammoFont.SetColor(Vector4(0.93f, 0.90f, 0.80f, 1.0f));      //いつもはクリーム色(枠に合わせる)。
    }
}

void Weapon::StartReload()
{
    isReloading = true;
    reloadTimer = reloadTime;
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
    
    //壁に当たるまでの距離。壁より向こうの敵には当てない。
    float hitDist = range;
    float wallDist = 0.0f;
    if (game->RayHitsWall(origin, origin + dir * range, wallDist)) {
        hitDist = wallDist;
    }

    //全ての敵について、線が当たるか調べる。
    for (int i = 0; i < Game::enemyNum; i++) {
        Enemy* enemy = game->enemy[i];
        if (enemy == nullptr || enemy->IsDead()) {
            continue;
        }

        //ロボットの体を、足元から胴体上部までの5つの球で表す(高さと半径)。
        static const float partY[5] = { 25.0f, 65.0f,  98.0f, 128.0f, 152.0f };
        static const float partR[5] = { 30.0f, 32.0f,  36.0f,  44.0f,  38.0f };

        //敵の大きさに合わせて、球の高さと半径を変える。
        float scale = enemy->GetHitScale();

        for (int p = 0; p < 5; p++) {
            Vector3 center = enemy->GetPosition();
            center.y += partY[p] * scale;

            //視線方向に、どれだけ進んだ所が球に一番近いか。
            Vector3 toCenter = center - origin;
            float t = toCenter.Dot(dir);
            if (t < 0.0f || t > hitDist) {
                continue;   //後ろにいる、射程外、またはもっと近くの敵に当たっている。
            }

            //線上の一番近い点と、球の中心との距離。
            Vector3 closest = origin + dir * t;
            Vector3 diff = center - closest;
            if (diff.Length() < partR[p] * scale) {
                hitDist = t;
                hitEnemy = enemy;
            }
        }
    }

    //一番近くで当たった敵にだけ、ダメージを与える。
    if (hitEnemy != nullptr) {
        hitEnemy->Damage(damage);
    }

    //弾を飛ばす。銃口から、狙ったところ(視線の先)に向かう。
    Vector3 target = origin + dir * hitDist;
    Vector3 bulletDir = target - muzzlePos;
    float bulletDist = bulletDir.Length();
    if (bulletDist > 1.0f) {
        bulletDir.Normalize();
        PlayerBullet* bullet = NewGO<PlayerBullet>(0, "playerBullet");
        bullet->Setup(muzzlePos, bulletDir, bulletDist);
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
        ammoFrameSprite.Draw(rc);
        ammoFont.Draw(rc);
        if (!isReloading) {
            infinitySprite.Draw(rc);
        }

        if (flashTimer > 0.0f) {
            flashSprite.Draw(rc);
        }
}
