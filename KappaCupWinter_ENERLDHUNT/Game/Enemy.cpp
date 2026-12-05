#include "stdafx.h"
#include "Enemy.h"
#include "Player.h"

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
        Move();
    }
    else if (state == enEnemyState_Attack) {
        Attack();
    }
    else if (state == enEnemyState_Return) {
        MoveToSpawn();
    }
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

    if (state == enEnemyState_Return) {
        rotation.SetRotationYFromDirectionXZ(toSpawn);  //戻るときは進む向きを向く。
    }
    else if (state != enEnemyState_Idle) {
        Rotation();
    }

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
}