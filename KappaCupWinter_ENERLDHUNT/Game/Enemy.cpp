#include "stdafx.h"
#include "Enemy.h"
#include "Player.h"
#include "Game.h"
#include "EnemyBullet.h"

Enemy::Enemy()
{
}

Enemy::~Enemy()
{
    //敵が消えたあとに、壁の判定だけが残らないようにする。
    characterController.RemoveRigidBoby();
}

bool Enemy::Start()
{
    player = FindGO<Player>("player");

    if (enemyType == enEnemyType_Heavy) {
        //重量型ロボット。
        modelRender.Init("Assets/modelData/robot_heavy.tkm");
        characterController.Init(40.0f, 110.0f, position);
        maxHp = 10;
        m_hp = maxHp;
        moveSpeed = 220.0f;
        attackRange = 180.0f;
        attackInterval = 1.5f;
        attackDamage = 30;
        hitScale = 1.4f;
        sightRange = 800.0f;     //脱出地点に近づいたら起きる。
        giveUpRange = 1300.0f;   //追跡をやめる距離(sightRangeより大きく)。
    }

    else if (enemyType == enEnemyType_Ranged) {
        //遠距離型ロボット。
        modelRender.Init("Assets/modelData/robot_ranged.tkm");
        characterController.Init(25.0f, 75.0f, position);
        maxHp = 2;
        m_hp = maxHp;
        moveSpeed = 250.0f;
        sightRange = 1800.0f;
        giveUpRange = 2400.0f;
        attackRange = 1200.0f;      //この距離まで近づいたら、止まって撃つ。
        attackInterval = 3.0f;      //撃ち終わってから、次の予告までの秒数。

        //赤い範囲(半透明)。
        laneRender.IniTranslucent("Assets/modelData/danger_lane.tkm", nullptr, 0, enModelUpAxisY, false);
        laneFillRender.IniTranslucent("Assets/modelData/danger_lane.tkm", nullptr, 0, enModelUpAxisY, false);
    }

    else {
        //接近型ロボット
        modelRender.Init("Assets/modelData/robot.tkm");
        characterController.Init(25.0f, 75.0f, position);
    }
    return true;
}

void Enemy::Update()
{
    /*if (isDead) {
        return;
    }*/

    if (isDead || player == nullptr) {
        return;
    }

    //休止中は動かない(見た目だけ更新する)。
    if (isDormant) {
        modelRender.SetPosition(position);
        modelRender.SetRotation(rotation);
        modelRender.Update();
        return;
    }

    //プレイヤーへの向きと距離を求める(高さは無視する)。
    toPlayer = player->position - position;
    toPlayer.y = 0.0f;
    distance = toPlayer.Length();
    if (distance > 0.0f) {
        toPlayer.Normalize();
    }

    ManageState();

    //水平方向の速度を決める(攻撃中は止まる)。
    velocity.x = 0.0f;
    velocity.z = 0.0f;
    if (state == enEnemyState_Chase) {
        if (!IsCharging()) {         //赤い範囲を出している間は止まる。
            Move();
        }
    }
    else if (state == enEnemyState_Attack) {
        Attack();
    }
    else if (state == enEnemyState_Return) {
        MoveToSpawn();
    }

    UpdateRangedShot();

    /*else {
        Attack();
    }*/

    //地面に付いていたら重力を無くす。空中なら重力を発生させる。
    if (characterController.IsOnGround()) {
        velocity.y = 0.0f;
    }
    else {
        velocity.y -= 6.0f;
    }

    //世界の外に落ちたら、最初の位置に戻す。
    if (position.y <= -500.0f) {
        position = spawnPosition;
        characterController.SetPosition(position);
        velocity.y = 0.0f;
    }

    //キャラクターコントローラーを使って座標を移動させる。
    //地面に付いていて待機中なら、物理計算を省く(FPS対策)。
    bool sleeping = (state == enEnemyState_Idle) && characterController.IsOnGround();
    if (!sleeping) {
        //階段などの段差で進めなくなったら、ジャンプして乗り越える。
        //(キャラクターコントローラーは段差を登れないため。)
        if ((state == enEnemyState_Chase || state == enEnemyState_Return) && characterController.IsOnGround()) {
            Vector3 moved = position - lastPos;
            moved.y = 0.0f;
            if (moved.Length() < moveSpeed / 60.0f * 0.3f) {
                stuckTimer += g_gameTime->GetFrameDeltaTime();
                if (stuckTimer > 0.2f) {
                    velocity.y = 240.0f;    //プレイヤーのジャンプと同じ強さ。
                    stuckTimer = 0.0f;
                }
            }
            else {
                stuckTimer = 0.0f;
            }
        }
        else {
            stuckTimer = 0.0f;
        }
        lastPos = position;

        position = characterController.Execute(velocity, 1.0f / 60.0f);
    }

    if (IsCharging()) {
        rotation.SetRotationYFromDirectionXZ(aimDir);   //狙いを固定した向きを向く。
    }
    else if (state == enEnemyState_Return) {
        rotation.SetRotationYFromDirectionXZ(toSpawn);
    }
    else if (state != enEnemyState_Idle) {
        Rotation();
    }

    UpdateLane();
    modelRender.SetPosition(position);
    modelRender.SetRotation(rotation);
    modelRender.Update();
}

void Enemy::ManageState()
{
    switch (state) {
    case enEnemyState_Idle:
        //プレイヤーが範囲に入ったら追跡する。
        if (distance <= sightRange) {
            state = enEnemyState_Chase;
        }
        break;

    case enEnemyState_Chase:
        if (distance > giveUpRange) {
            //遠くに行かれた。見失う。
            state = enEnemyState_Search;
            loseTimer = 0.0f;
        }
        else if (distance < attackRange) {
            //攻撃の距離に入った。
            attackTimer = 0.5f;       //着いてから0.5秒後に最初の攻撃。
            state = enEnemyState_Attack;
        }
        break;

    case enEnemyState_Attack:
        if (distance > giveUpRange) {
            state = enEnemyState_Search;
            loseTimer = 0.0f;
        }
        else if (distance >= attackRange) {
            //離れられたので、また追いかける。
            state = enEnemyState_Chase;
        }
        break;

    case enEnemyState_Search:
        if (distance <= sightRange) {
            //また見つけた。
            state = enEnemyState_Chase;
            break;
        }
        //その場で探す。一定時間たったら戻り始める。
        loseTimer += g_gameTime->GetFrameDeltaTime();
        if (loseTimer >= loseTime) {
            state = enEnemyState_Return;
            returnBestDist = 100000.0f;
            returnStuckTimer = 0.0f;
        }
        break;

    case enEnemyState_Return:
    {
        if (distance <= sightRange) {
            //戻る途中でまた見つけた。
            state = enEnemyState_Chase;
            break;
        }

        //元の場所までの距離。
        Vector3 diff = spawnPosition - position;
        diff.y = 0.0f;
        float spawnDist = diff.Length();

        if (spawnDist < 50.0f) {
            state = enEnemyState_Idle;  //元の場所に着いたら待機に戻る。
            break;
        }

        //元の場所に近づけているか調べる。
        if (spawnDist < returnBestDist - 10.0f) {
            //10cm以上、今までで一番近づけた。
            returnBestDist = spawnDist;
            returnStuckTimer = 0.0f;
        }
        else {
            //近づけていない(壁に引っかかっているなど)。
            returnStuckTimer += g_gameTime->GetFrameDeltaTime();
            if (returnStuckTimer >= warpTime) {
                //ワープして元の場所に戻す。
                position = spawnPosition;
                characterController.SetPosition(position);
                velocity.x = 0.0f;
                velocity.y = 0.0f;
                velocity.z = 0.0f;
                lastPos = position;
                state = enEnemyState_Idle;
            }
            break;
        }
        }
    }
}

void Enemy::Move()
{
    //プレイヤーに向かう速度を決める。実際の移動はUpdate()でぶつかり判定つきで行う。
    velocity.x = toPlayer.x * moveSpeed;
    velocity.z = toPlayer.z * moveSpeed;
}

void Enemy::MoveToSpawn()
{
    //元の場所に向かう速度を決める。
    toSpawn = spawnPosition - position;
    toSpawn.y = 0.0f;
    if (toSpawn.Length() > 0.0f) {
        toSpawn.Normalize();
    }
    velocity.x = toSpawn.x * moveSpeed;
    velocity.z = toSpawn.z * moveSpeed;
}

void Enemy::Attack()
{
    //遠距離型は、ここでは攻撃しない(UpdateRangedShotで撃つ)。
    if (enemyType == enEnemyType_Ranged) {
        return;
    }

    //一定の間隔でダメージを与える。
    attackTimer -= g_gameTime->GetFrameDeltaTime();
    if (attackTimer <= 0.0f) {
        player->Damage(attackDamage);
        attackTimer = attackInterval;
    }
}

void Enemy::Rotation()
{
    //プレイヤーの方を向く。
    if (distance > 0.0f) {
        rotation.SetRotationYFromDirectionXZ(toPlayer);
    }
}

void Enemy::Damage(int damage)
{
    if (isDead || isDormant) {
        return;
    }

    m_hp -= damage;
    
    if (m_hp <= 0) {
        //倒された。消さずに、倒れた状態にする。
        isDead = true;
        shotPhase = enShotPhase_Wait;
        //壁の判定を世界の外へ動かして、邪魔にならないようにする。
        characterController.SetPosition(Vector3(0.0f, -10000.0f, 0.0f));
    }
}

void Enemy::Revive()
{
    isDead = false;
    m_hp = maxHp;
    position = spawnPosition;
    velocity.x = 0.0f;
    velocity.y = 0.0f;
    velocity.z = 0.0f;
    characterController.SetPosition(position);
    state = enEnemyState_Idle;
    attackTimer = 0.0f;
    shotPhase = enShotPhase_Wait;
}

void Enemy::Activate(const Vector3& pos)
{
    isDormant = false;
    position = pos;
    spawnPosition = pos;                    //ここが持ち場になる。
    characterController.SetPosition(position);
    velocity = Vector3::Zero;
    lastPos = position;
    state = enEnemyState_Idle;
}

void Enemy::Render(RenderContext& rc)
{
    if (isDead) {
        return;
    }

    modelRender.Draw(rc);

    if (IsCharging()) {
        laneRender.Draw(rc);
        laneFillRender.Draw(rc);
    }
}

Vector3 Enemy::GetMuzzlePosition() const
{
    //モデルの砲口の位置(右に46、高さ110、前に76)。
    Vector3 offset(46.0f, 110.0f, 76.0f);
    rotation.Apply(offset);
    return position + offset;
}

void Enemy::UpdateRangedShot()
{
    if (enemyType != enEnemyType_Ranged) {
        return;
    }
    float dt = g_gameTime->GetFrameDeltaTime();

    if (shotPhase == enShotPhase_Wait) {
        attackTimer -= dt;
        if (state == enEnemyState_Attack && attackTimer <= 0.0f) {
            //銃口からプレイヤーへの向きを固定して、赤い範囲を出し始める。
            Vector3 muzzle = GetMuzzlePosition();
            aimDir = player->position - muzzle;
            aimDir.y = 0.0f;
            if (aimDir.Length() > 0.0f) {
                aimDir.Normalize();
            }
            else {
                aimDir = toPlayer;
            }

            //壁があれば、赤い範囲と弾はそこまでにする(銃口は体の76cm前)。
            Vector3 bodyPos = position;
            bodyPos.y += 110.0f;
            float wallDist = 0.0f;
            curLaneLength = laneLength;
            if (game != nullptr && game->RayHitsWall(bodyPos, bodyPos + aimDir * (laneLength + 76.0f), wallDist)) {
                curLaneLength = wallDist - 76.0f;
                if (curLaneLength < 50.0f) {
                    curLaneLength = 50.0f;
                }
            }

            chargeTimer = 0.0f;
            shotPhase = enShotPhase_Charge;
        }
        return;
    }

    //赤い範囲を出している間。時間になったら撃つ。
    chargeTimer += dt;
    if (chargeTimer >= chargeTime) {
        FireBullet();
        shotPhase = enShotPhase_Wait;
        attackTimer = attackInterval;
    }
}

void Enemy::FireBullet()
{
    EnemyBullet* bullet = NewGO<EnemyBullet>(0, "enemyBullet");
    bullet->Setup(GetMuzzlePosition(), aimDir, laneWidth, curLaneLength, this, game);
}

void Enemy::UpdateLane()
{
    if (!IsCharging()) {
        return;
    }

    Vector3 muzzle = GetMuzzlePosition();
    Quaternion laneRot;
    laneRot.SetRotationYFromDirectionXZ(aimDir);

    float t = chargeTimer / chargeTime;
    if (t < 0.01f) t = 0.01f;
    if (t > 1.0f) t = 1.0f;

    //赤い範囲の全体(薄い)。地面から少し浮かせる。
    laneRender.SetPosition(Vector3(muzzle.x, position.y + 4.0f, muzzle.z));
    laneRender.SetRotation(laneRot);
    laneRender.SetScale(Vector3(laneWidth / 100.0f, 1.0f, curLaneLength / 100.0f));
    laneRender.Update();

    //時間とともに伸びる部分(濃い)。
    laneFillRender.SetPosition(Vector3(muzzle.x, position.y + 6.0f, muzzle.z));
    laneFillRender.SetRotation(laneRot);
    laneFillRender.SetScale(Vector3(laneWidth / 100.0f, 1.0f, curLaneLength * t / 100.0f));
    laneFillRender.Update();
}