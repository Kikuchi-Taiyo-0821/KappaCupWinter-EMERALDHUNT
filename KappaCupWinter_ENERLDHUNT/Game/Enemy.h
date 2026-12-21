#pragma once
#include "sound/SoundSource.h"
class Player;
class Game;
class Enemy : public IGameObject
{
public:
    Enemy();
    ~Enemy();
    bool Start();
    void Update();
    void Render(RenderContext& rc);

    //撃つ処理から使う関数。
    const Vector3& GetPosition() const { return position; }
    void SetPosition(const Vector3& pos) { position = pos; spawnPosition = pos; }
    void Damage(int damage);
    bool IsDead() const { return isDead; }
    void Revive();

    //敵の種類。NewGOしたあと(Startの前)にSetTypeで決める。
    enum EnEnemyType {
        enEnemyType_Normal,     //接近型。
        enEnemyType_Heavy,      //重量型(ボス)。
        enEnemyType_Ranged,     //遠距離型。
    };
    void SetType(EnEnemyType type) { enemyType = type; }
    float GetHitScale() const { return hitScale; }   //当たり判定の大きさ(接近型が1.0)。

    //休止中(動かず、攻撃もされない)にする。
    void SetDormant(bool dormant) { isDormant = dormant; }
    //起動して、指定した場所に配置し直す。そこが持ち場になる。
    void Activate(const Vector3& pos);
    //弾が敵の一覧を見るために使う。
    void SetGame(Game* gameObj) { game = gameObj; }

private:
    enum EnEnemyState {
        enEnemyState_Idle,      //待機(プレイヤーが遠い)。
        enEnemyState_Chase,     //追跡。
        enEnemyState_Attack,    //攻撃。
        enEnemyState_Search,    //見失った。その場で探す。
        enEnemyState_Return,    //元の場所に戻る。
    };

    void Move();
    void Rotation();
    void Attack();
    void MoveToSpawn();
    void ManageState();
    void UpdateRangedShot();            //遠距離型の射撃の進行。
    void UpdateLane();                  //赤い範囲の表示を更新する。
    void FireBullet();                  //弾を撃つ。
    void UpdateAnimation();             //歩き・攻撃の動き(見た目だけ)。
    void UpdateMoveSound(bool moving);  //移動音の音量を更新する。
    void PlayAttackSe();                //攻撃音を鳴らす。
    void FaceStartPoint();              //スタート地点の方を向く。
    Vector3 GetMuzzlePosition() const;  //銃口の位置。

    ModelRender modelRender;
    SoundSource* moveSe = nullptr;      //移動音(接近型・遠距離型だけ)。
    CharacterController characterController;   //壁・地面との判定用。
    Vector3 position;
    Vector3 spawnPosition;                     //復活する位置。
    Vector3 startPoint = Vector3(0.0f, 0.0f, -2700.0f);   //スタート地点(待機中はこの方向を向く)。
    Vector3 velocity;                          //移動の速度(重力を含む)。
    Vector3 lastPos;                           //前のフレームの位置(進めているか調べる用)。
    float stuckTimer = 0.0f;                   //進めない状態が続いた時間。
    Quaternion rotation;
    Player* player = nullptr;
    EnEnemyState state = enEnemyState_Idle;
    Vector3 toPlayer;                   //プレイヤーへの向き(水平、長さ1)。
    float distance = 0.0f;              //プレイヤーまでの距離。
    bool isDead = false;                //倒されたか。
    int maxHp = 3;
    int m_hp = maxHp;
    

    //ロボットごとに変える値。
    float moveSpeed = 400.0f;           //歩く速さ。
    //float moveSpeed = 0.0f;           //確認用。
    float sightRange = 1500.0f;         //この距離まで近づかれたら追いかけ始める。
    float giveUpRange = 2000.0f;        //この距離より遠くに行かれたら追跡をやめる(sightRangeより大きくする)。
    float loseTime = 3.0f;              //見失ってから、この秒数たったら元の場所に戻り始める。
    float loseTimer = 0.0f;
    float warpTime = 5.0f;              //戻る途中で、この秒数たっても元の場所に近づけなければワープする。
    float returnBestDist = 0.0f;        //戻る途中で、元の場所に一番近づけた距離。
    float returnStuckTimer = 0.0f;      //元の場所に近づけていない時間。
    Vector3 toSpawn;                    //元の場所への向き(水平、長さ1)。
    float attackRange = 150.0f;         //この距離まで近づいたら攻撃する。
    float attackInterval = 1.0f;        //攻撃の間隔(秒)。
    float attackTimer = 0.0f;
    int attackDamage = 10;              //1回の攻撃のダメージ。
    EnEnemyType enemyType = enEnemyType_Normal;
    float hitScale = 1.0f;
    bool isDormant = false;     //休止中か(ボスの起動前)。

    Game* game = nullptr;

    //遠距離型の射撃用。
    enum EnShotPhase {
        enShotPhase_Wait,       //次の射撃を待っている。
        enShotPhase_Charge,     //赤い範囲を出している(狙いは固定済み)。
    };
    bool IsCharging() const { return shotPhase == enShotPhase_Charge; }
    ModelRender laneRender;             //赤い範囲。
    ModelRender laneFillRender;         //赤い範囲の中で、時間とともに伸びる部分。
    EnShotPhase shotPhase = enShotPhase_Wait;
    Vector3 aimDir;                     //固定した撃つ向き(水平、長さ1)。
    float chargeTime = 1.2f;            //赤い範囲を出してから撃つまでの秒数。
    float chargeTimer = 0.0f;
    float laneWidth = 140.0f;           //赤い範囲の幅。
    float laneLength = 1800.0f;         //赤い範囲の長さ(弾の射程)。
    float curLaneLength = 1800.0f;      //赤い範囲の長さ(壁があれば短くなる)。

    //アニメーション用(見た目だけ)。
    float animTimer = 0.0f;             //歩きの揺れの時間。
    float breathTimer = 0.0f;           //待機の呼吸の時間。
    float moveBlend = 0.0f;             //歩きの揺れの強さ(0～1、なめらかに変える)。
    float attackAnimTimer = 0.0f;       //近接攻撃の動きの残り時間。
    float attackAnimTime = 0.35f;       //近接攻撃の動きの長さ(秒)。
    float fireAnimTimer = 0.0f;         //射撃の反動の残り時間。
    const float fireAnimTime = 0.3f;    //射撃の反動の長さ(秒)。
    ModelRender legRender[2];           //脚(0=左、1=右)。
    ModelRender armRender[2];           //腕(0=左、1=右)。接近型・重量型だけ。
    bool hasArms = false;
    Vector3 hipPos[2];                  //脚の付け根(関節)の位置。
    Vector3 shoulderPos[2];             //腕の付け根(関節)の位置。
    bool attackHitPending = false;      //腕を振り下ろす瞬間にダメージを与える待ち。
    int attackSide = 0;                 //次に攻撃に使う腕(接近型は左右交互)。
};

