#include "stdafx.h"
#include "Enemy.h"
#include "Player.h"

Enemy::Enemy()
{
    //接近型ロボットのモデル。
    modelRender.Init("Assets/modelData/robot.tkm");
}

Enemy::~Enemy()
{
    //敵が消えたあとに、壁の判定だけが残らないようにする。
    characterController.RemoveRigidBoby();
}

bool Enemy::Start()
{
    player = FindGO<Player>("player");
    characterController.Init(25.0f, 75.0f, position);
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
        if (state == enEnemyState_Chase && characterController.IsOnGround()) {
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

    if (state != enEnemyState_Idle) {
        Rotation();
    }

    modelRender.SetPosition(position);
    modelRender.SetRotation(rotation);
    modelRender.Update();
}

void Enemy::ManageState()
{
    if (distance > sightRange) {
        state = enEnemyState_Idle;
        return;
    }

    if (distance < attackRange) {
        //攻撃の距離に入った。
        if (state != enEnemyState_Attack) {
            attackTimer = 0.5f;     //着いてから0.5秒後に最初の攻撃。
        }
        state = enEnemyState_Attack;
    }
    else {
        state = enEnemyState_Chase;
    }
}

void Enemy::Move()
{
    //プレイヤーに向かう速度を決める。実際の移動はUpdate()でぶつかり判定つきで行う。
    velocity.x = toPlayer.x * moveSpeed;
    velocity.z = toPlayer.z * moveSpeed;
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
    if (isDead) {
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

void Enemy::Render(RenderContext& rc)
{
    if (isDead) {
        return;
    }

    modelRender.Draw(rc);
}