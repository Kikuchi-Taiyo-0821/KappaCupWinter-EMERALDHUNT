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
        //modelRender.Init("Assets/modelData/robot_heavy.tkm");
        modelRender.Init("Assets/modelData/robot_heavy_body.tkm");
        legRender[0].Init("Assets/modelData/robot_heavy_legL.tkm");
        legRender[1].Init("Assets/modelData/robot_heavy_legR.tkm");
        armRender[0].Init("Assets/modelData/robot_heavy_armL.tkm");
        armRender[1].Init("Assets/modelData/robot_heavy_armR.tkm");
        hasArms = true;
        hipPos[0] = Vector3(-24.65f, 121.6f, 0.0f);
        hipPos[1] = Vector3(24.65f, 121.6f, 0.0f);
        shoulderPos[0] = Vector3(-66.7f, 186.88f, 12.15f);
        shoulderPos[1] = Vector3(66.7f, 186.88f, 12.15f);
        characterController.Init(40.0f, 110.0f, position);
        maxHp = 10;
        m_hp = maxHp;
        moveSpeed = 220.0f;
        attackRange = 180.0f;
        attackInterval = 1.5f;
        attackDamage = 30;
        hitScale = 1.4f;
        attackAnimTime = 0.6f;   //攻撃の動きをゆっくり大きくする。
        sightRange = 800.0f;     //脱出地点に近づいたら起きる。
        giveUpRange = 1300.0f;   //追跡をやめる距離(sightRangeより大きく)。
    }

    else if (enemyType == enEnemyType_Ranged) {
        //遠距離型ロボット。
        //modelRender.Init("Assets/modelData/robot_ranged.tkm");
        modelRender.Init("Assets/modelData/robot_ranged_body.tkm");
        legRender[0].Init("Assets/modelData/robot_ranged_legL.tkm");
        legRender[1].Init("Assets/modelData/robot_ranged_legR.tkm");
        hipPos[0] = Vector3(-17.0f, 95.0f, 0.0f);
        hipPos[1] = Vector3(17.0f, 95.0f, 0.0f);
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
        //modelRender.Init("Assets/modelData/robot.tkm");
        modelRender.Init("Assets/modelData/robot_body.tkm");
        legRender[0].Init("Assets/modelData/robot_legL.tkm");
        legRender[1].Init("Assets/modelData/robot_legR.tkm");
        armRender[0].Init("Assets/modelData/robot_armL.tkm");
        armRender[1].Init("Assets/modelData/robot_armR.tkm");
        hasArms = true;
        hipPos[0] = Vector3(-17.0f, 95.0f, 0.0f);
        hipPos[1] = Vector3(17.0f, 95.0f, 0.0f);
        shoulderPos[0] = Vector3(-46.0f, 146.0f, 9.0f);
        shoulderPos[1] = Vector3(46.0f, 146.0f, 9.0f);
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
       /* modelRender.SetPosition(position);
        modelRender.SetRotation(rotation);
        modelRender.Update();
        return;*/
        UpdateAnimation();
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
    //UpdateAnimation();     //位置・向き・大きさに動きを足して、modelRenderに渡す。
    //modelRender.Update();
    UpdateAnimation();       //体・脚・腕の位置と向きを決めて、更新する。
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

//void Enemy::Attack()
//{
//    //遠距離型は、ここでは攻撃しない(UpdateRangedShotで撃つ)。
//    if (enemyType == enEnemyType_Ranged) {
//        return;
//    }
//
//    //一定の間隔でダメージを与える。
//    attackTimer -= g_gameTime->GetFrameDeltaTime();
//    if (attackTimer <= 0.0f) {
//        player->Damage(attackDamage);
//        attackTimer = attackInterval;
//        attackAnimTimer = attackAnimTime;   //攻撃の動きを始める。
//    }
//}

void Enemy::Attack()
{
    //遠距離型は、ここでは攻撃しない(UpdateRangedShotで撃つ)。
    if (enemyType == enEnemyType_Ranged) {
        return;
    }

    //一定の間隔で、攻撃の動きを始める。
    attackTimer -= g_gameTime->GetFrameDeltaTime();
    if (attackTimer <= 0.0f) {
        attackAnimTimer = attackAnimTime;
        attackHitPending = true;
        attackSide = 1 - attackSide;        //次は反対の腕。
        attackTimer = attackInterval;
    }

    //腕を振り下ろす瞬間(動きの半分)に、ダメージを与える。
    if (attackHitPending && attackAnimTimer > 0.0f) {
        float p = 1.0f - attackAnimTimer / attackAnimTime;
        if (p >= 0.5f) {
            attackHitPending = false;
            if (distance < attackRange * 1.5f) {    //振り下ろす前に離れられたら当たらない。
                player->Damage(attackDamage);
            }
        }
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
    attackAnimTimer = 0.0f;
    attackHitPending = false;
    fireAnimTimer = 0.0f;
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

    legRender[0].Draw(rc);
    legRender[1].Draw(rc);
    if (hasArms) {
        armRender[0].Draw(rc);
        armRender[1].Draw(rc);
    }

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
        fireAnimTimer = fireAnimTime;   //反動の動きを始める。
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

//void Enemy::UpdateAnimation()
//{
//    const float PI = 3.14159265f;
//    float dt = g_gameTime->GetFrameDeltaTime();
//
//    //種類ごとの歩きの値(速さ・上下・左右の傾き・前傾)。
//    float walkFreq = 10.0f, walkBob = 5.0f, walkRoll = 5.0f, walkLean = 8.0f;
//    if (enemyType == enEnemyType_Heavy) {
//        walkFreq = 6.0f; walkBob = 4.0f; walkRoll = 3.0f; walkLean = 4.0f;
//    }
//    else if (enemyType == enEnemyType_Ranged) {
//        walkFreq = 9.0f; walkBob = 4.0f; walkRoll = 4.0f; walkLean = 6.0f;
//    }
//
//    //歩いているか(地面の上で、水平に動いている)。
//    bool moving = (fabsf(velocity.x) + fabsf(velocity.z) > 1.0f) && characterController.IsOnGround();
//    float target = moving ? 1.0f : 0.0f;
//    moveBlend += (target - moveBlend) * fminf(1.0f, dt * 10.0f);   //なめらかに切り替える。
//    if (moving) {
//        animTimer += dt * walkFreq;
//    }
//    breathTimer += dt;
//
//    float offY = fabsf(sinf(animTimer)) * walkBob * moveBlend;     //上下の弾み。
//    float rollDeg = sinf(animTimer) * walkRoll * moveBlend;        //左右の傾き。
//    float leanDeg = walkLean * moveBlend;                          //前傾(+で前に倒れる)。
//    float offForward = 0.0f;    //前後にずらす距離。
//    float offRight = 0.0f;      //左右にずらす距離。
//    float yawDeg = 0.0f;        //見回す角度。
//    float scaleY = 1.0f + sinf(breathTimer * 2.0f) * 0.01f;        //呼吸。
//    float scaleXZ = 1.0f;
//
//    //見失った時は、その場で左右を見回す。
//    if (state == enEnemyState_Search) {
//        yawDeg = sinf(loseTimer * 3.0f) * 35.0f;
//    }
//
//    //近接攻撃(前にのめって叩きつける)。
//    if (attackAnimTimer > 0.0f) {
//        attackAnimTimer -= dt;
//        float p = 1.0f - attackAnimTimer / attackAnimTime;
//        p = fminf(1.0f, fmaxf(0.0f, p));
//        float s = sinf(PI * p);     //0→1→0。
//        if (enemyType == enEnemyType_Heavy) {
//            leanDeg += 30.0f * s;
//            offForward += 15.0f * s;
//            offY -= 12.0f * s;      //叩きつける時に沈む。
//            scaleY -= 0.06f * s;
//            scaleXZ += 0.03f * s;
//        }
//        else {
//            leanDeg += 25.0f * s;
//            offForward += 25.0f * s;
//            scaleY -= 0.04f * s;
//        }
//    }
//
//    //遠距離型。
//    if (enemyType == enEnemyType_Ranged) {
//        if (IsCharging()) {
//            //赤い範囲を出している間は、体を震わせて構える。
//            float t = chargeTimer / chargeTime;
//            leanDeg -= 6.0f * t;
//            offRight = sinf(chargeTimer * 60.0f) * 1.5f * t;
//        }
//        if (fireAnimTimer > 0.0f) {
//            //撃った瞬間に後ろへ反動、そのあと元に戻る。
//            fireAnimTimer -= dt;
//            float p = 1.0f - fireAnimTimer / fireAnimTime;
//            p = fminf(1.0f, fmaxf(0.0f, p));
//            float s = (1.0f - p) * (1.0f - p);
//            leanDeg -= 14.0f * s;
//            offForward -= 18.0f * s;
//        }
//    }
//
//    //向き(傾け→左右に傾け→見回し→本来の向き)。
//    Quaternion qLean, qRoll, qYaw, qTmp, qLocal, qFinal;
//    qLean.SetRotationDeg(Vector3::AxisX, leanDeg);
//    qRoll.SetRotationDeg(Vector3::AxisZ, rollDeg);
//    qYaw.SetRotationDeg(Vector3::AxisY, yawDeg);
//    qTmp.Multiply(qLean, qRoll);
//    qLocal.Multiply(qTmp, qYaw);
//    qFinal.Multiply(qLocal, rotation);
//
//    //敵の前と右(ワールドで見た向き)。
//    Vector3 fwd(0.0f, 0.0f, 1.0f);
//    Vector3 right(1.0f, 0.0f, 0.0f);
//    rotation.Apply(fwd);
//    rotation.Apply(right);
//
//    Vector3 drawPos = position + fwd * offForward + right * offRight;
//    drawPos.y += offY;
//
//    modelRender.SetPosition(drawPos);
//    modelRender.SetRotation(qFinal);
//    modelRender.SetScale(Vector3(scaleXZ, scaleY, scaleXZ));
//}

void Enemy::UpdateAnimation()
{
    const float PI = 3.14159265f;
    float dt = g_gameTime->GetFrameDeltaTime();

    //種類ごとの歩きの値(速さ・上下・左右の傾き・前傾・脚の振り・腕の振り)。
    float walkFreq = 10.0f, walkBob = 3.0f, walkRoll = 3.0f, walkLean = 6.0f;
    float legSwing = 35.0f, armSwing = 20.0f;
    if (enemyType == enEnemyType_Heavy) {
        walkFreq = 6.0f; walkBob = 3.0f; walkRoll = 2.0f; walkLean = 3.0f;
        legSwing = 22.0f; armSwing = 12.0f;
    }
    else if (enemyType == enEnemyType_Ranged) {
        walkFreq = 9.0f; walkBob = 3.0f; walkRoll = 3.0f; walkLean = 5.0f;
        legSwing = 30.0f; armSwing = 0.0f;
    }

    //歩いているか(地面の上で、水平に動いている)。
    bool moving = (fabsf(velocity.x) + fabsf(velocity.z) > 1.0f) && characterController.IsOnGround();
    float target = moving ? 1.0f : 0.0f;
    moveBlend += (target - moveBlend) * fminf(1.0f, dt * 10.0f);   //なめらかに切り替える。
    if (moving) {
        animTimer += dt * walkFreq;
    }
    breathTimer += dt;

    float offY = fabsf(sinf(animTimer)) * walkBob * moveBlend;     //上下の弾み。
    float rollDeg = sinf(animTimer) * walkRoll * moveBlend;        //左右の傾き。
    float leanDeg = walkLean * moveBlend;                          //前傾(+で前に倒れる)。
    float offForward = 0.0f;    //前後にずらす距離。
    float offRight = 0.0f;      //左右にずらす距離。
    float yawDeg = 0.0f;        //見回す角度。
    float scaleY = 1.0f + sinf(breathTimer * 2.0f) * 0.01f;        //呼吸。
    float scaleXZ = 1.0f;

    //脚と腕の角度(0=左、1=右)。脚は左右で逆、腕は同じ側の脚と逆に振る。
    float legSwingDeg = sinf(animTimer) * legSwing * moveBlend;
    float armSwingDeg = sinf(animTimer) * armSwing * moveBlend;
    float legDeg[2] = { -legSwingDeg, legSwingDeg };
    float armDeg[2] = { armSwingDeg, -armSwingDeg };

    //見失った時は、その場で左右を見回す。
    if (state == enEnemyState_Search) {
        yawDeg = sinf(loseTimer * 3.0f) * 35.0f;
    }

    //近接攻撃(腕を振り上げて、爪を振り下ろす)。
    if (attackAnimTimer > 0.0f) {
        attackAnimTimer -= dt;
        float p = 1.0f - attackAnimTimer / attackAnimTime;
        p = fminf(1.0f, fmaxf(0.0f, p));

        float swing = 0.0f;     //腕の角度(+で後ろ上に上がる、-で前に振り下ろす)。
        float body = 0.0f;      //体の前のめり具合(-で反る、+で前に倒れる)。
        if (p < 0.4f) {         //振り上げる。
            float t = p / 0.4f;
            t = 1.0f - (1.0f - t) * (1.0f - t);
            swing = 140.0f * t;
            body = -0.4f * t;
        }
        else if (p < 0.6f) {    //振り下ろす(ここでダメージ)。
            float t = (p - 0.4f) / 0.2f;
            swing = 140.0f - 210.0f * t;
            body = -0.4f + 1.4f * t;
        }
        else {                  //戻す。
            float t = (p - 0.6f) / 0.4f;
            t = t * t * (3.0f - 2.0f * t);
            swing = -70.0f * (1.0f - t);
            body = 1.0f - t;
        }
        float down = fmaxf(body, 0.0f);     //前のめりの時だけ使う値。

        if (enemyType == enEnemyType_Heavy) {
            //両腕で叩きつける。
            armDeg[0] = swing;
            armDeg[1] = swing;
            leanDeg += 30.0f * body;
            offForward += 15.0f * body;
            offY -= 12.0f * down;           //叩きつける時に沈む。
            scaleY -= 0.06f * down;
            scaleXZ += 0.03f * down;
        }
        else {
            //片腕で爪を振る(左右交互)。もう片方は少しだけ動く。
            armDeg[attackSide] = swing;
            armDeg[1 - attackSide] = swing * 0.3f;
            leanDeg += 22.0f * body;
            offForward += 20.0f * body;
            scaleY -= 0.04f * down;
        }
    }

    //遠距離型。
    if (enemyType == enEnemyType_Ranged) {
        if (IsCharging()) {
            //赤い範囲を出している間は、体を震わせて構える。
            float t = chargeTimer / chargeTime;
            leanDeg -= 6.0f * t;
            offRight = sinf(chargeTimer * 60.0f) * 1.5f * t;
        }
        if (fireAnimTimer > 0.0f) {
            //撃った瞬間に後ろへ反動、そのあと元に戻る。
            fireAnimTimer -= dt;
            float p = 1.0f - fireAnimTimer / fireAnimTime;
            p = fminf(1.0f, fmaxf(0.0f, p));
            float s = (1.0f - p) * (1.0f - p);
            leanDeg -= 14.0f * s;
            offForward -= 18.0f * s;
        }
    }

    //体の向き(傾け→左右に傾け→見回し→本来の向き)。
    Quaternion qLean, qRoll, qYaw, qTmp, qLocal, qFinal;
    qLean.SetRotationDeg(Vector3::AxisX, leanDeg);
    qRoll.SetRotationDeg(Vector3::AxisZ, rollDeg);
    qYaw.SetRotationDeg(Vector3::AxisY, yawDeg);
    qTmp.Multiply(qLean, qRoll);
    qLocal.Multiply(qTmp, qYaw);
    qFinal.Multiply(qLocal, rotation);

    //敵の前と右(ワールドで見た向き)。
    Vector3 fwd(0.0f, 0.0f, 1.0f);
    Vector3 right(1.0f, 0.0f, 0.0f);
    rotation.Apply(fwd);
    rotation.Apply(right);

    Vector3 drawPos = position + fwd * offForward + right * offRight;
    drawPos.y += offY;
    Vector3 scl(scaleXZ, scaleY, scaleXZ);

    //胴体。
    modelRender.SetPosition(drawPos);
    modelRender.SetRotation(qFinal);
    modelRender.SetScale(scl);
    modelRender.Update();

    //脚・腕は、関節の位置を胴体について動かし、関節を中心に回す。
    auto placePart = [&](ModelRender& part, const Vector3& pivot, float jointDeg) {
        Vector3 off(pivot.x * scl.x, pivot.y * scl.y, pivot.z * scl.z);
        qFinal.Apply(off);
        Quaternion qJoint, qPart;
        qJoint.SetRotationDeg(Vector3::AxisX, jointDeg);
        qPart.Multiply(qJoint, qFinal);
        part.SetPosition(drawPos + off);
        part.SetRotation(qPart);
        part.SetScale(scl);
        part.Update();
        };
    placePart(legRender[0], hipPos[0], legDeg[0]);
    placePart(legRender[1], hipPos[1], legDeg[1]);
    if (hasArms) {
        placePart(armRender[0], shoulderPos[0], armDeg[0]);
        placePart(armRender[1], shoulderPos[1], armDeg[1]);
    }
}