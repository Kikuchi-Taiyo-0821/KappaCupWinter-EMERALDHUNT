#include "stdafx.h"
#include "EnemyBullet.h"
#include "Enemy.h"
#include "Game.h"
#include "Player.h"

EnemyBullet::EnemyBullet()
{
}

EnemyBullet::~EnemyBullet()
{
}

void EnemyBullet::Setup(const Vector3& start, const Vector3& direction, float width, float length,
    Enemy* shooter, Game* gameObj)
{
    startPos = start;
    dir = direction;
    halfWidth = width * 0.5f;
    maxLength = length;
    owner = shooter;
    game = gameObj;
}

bool EnemyBullet::Start()
{
    modelRender.Init("Assets/modelData/enemy_beam.tkm");
    modelRender.SetPosition(startPos);
    modelRender.SetScale(Vector3(1.0f, 1.0f, 1.5f));

    // モデルの+Zを進行方向dirへ向ける
    Vector3 axis;
    axis.Cross(Vector3::AxisZ, dir);
    float d = Vector3::AxisZ.Dot(dir);
    Quaternion rot;
    if (axis.Length() > 0.0001f) {
        axis.Normalize();
        rot.SetRotation(axis, acosf(max(-1.0f, min(1.0f, d))));
    }
    else if (d < 0.0f) {
        rot.SetRotationDegY(180.0f);   // 真後ろ向き
    }
    modelRender.SetRotation(rot);
    modelRender.Update();
    return true;
}

//対象が、赤い範囲(fromからtoまで進んだ部分)の中にいるか。
bool EnemyBullet::IsInLane(const Vector3& target, float targetRadius, float from, float to) const
{
    //別の階にいる相手には当てない。
    float groundY = startPos.y - muzzleHeight;
    if (fabsf(target.y - groundY) > 200.0f) {
        return false;
    }

    Vector3 rel = target - startPos;
    float along = rel.x * dir.x + rel.z * dir.z;            //進行方向にどれだけ先か。
    float lateral = fabsf(rel.x * dir.z - rel.z * dir.x);   //帯の中心からどれだけ横にずれているか。

    return along >= from - targetRadius
        && along <= to + targetRadius
        && lateral <= halfWidth + targetRadius;
}

void EnemyBullet::CheckHit(float from, float to)
{
    //プレイヤー。
    if (hitPlayer == false && IsInLane(player->position, 10.0f, from, to)) {
        hitPlayer = true;
        player->Damage(playerDamage);
    }

    //敵(敵味方の区別なし)。
    for (int i = 0; i < Game::enemyNum && i < maxEnemy; i++) {
        Enemy* enemy = game->enemy[i];
        if (enemy == nullptr || enemy == owner || enemy->IsDead() || hitEnemy[i]) {
            continue;
        }
        float radius = 40.0f * enemy->GetHitScale();
        if (IsInLane(enemy->GetPosition(), radius, from, to)) {
            hitEnemy[i] = true;
            enemy->Damage(enemyDamage);
        }
    }
}

void EnemyBullet::Update()
{
    //ゲームが終わってプレイヤーがいなくなったら、弾も消える。
    player = FindGO<Player>("player");
    if (player == nullptr || game == nullptr) {
        DeleteGO(this);
        return;
    }

    float from = traveled;
    traveled += speed * g_gameTime->GetFrameDeltaTime();
    if (traveled > maxLength) {
        traveled = maxLength;
    }

    //今のフレームで進んだ区間にいる相手に当てる。
    CheckHit(from, traveled);

    if (traveled >= maxLength) {
        DeleteGO(this);
        return;
    }

    modelRender.SetPosition(startPos + dir * traveled);
    modelRender.Update();
}

void EnemyBullet::Render(RenderContext& rc)
{
    modelRender.Draw(rc);
}