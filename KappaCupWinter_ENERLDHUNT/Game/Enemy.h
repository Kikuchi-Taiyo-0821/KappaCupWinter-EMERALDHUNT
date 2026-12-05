#pragma once
class Player;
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
    };
    void SetType(EnEnemyType type) { enemyType = type; }
    float GetHitScale() const { return hitScale; }   //当たり判定の大きさ(接近型が1.0)。

    //休止中(動かず、攻撃もされない)にする。
    void SetDormant(bool dormant) { isDormant = dormant; }
    //起動して、指定した場所に配置し直す。そこが持ち場になる。
    void Activate(const Vector3& pos);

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

    ModelRender modelRender;
    CharacterController characterController;   //壁・地面との判定用。
    Vector3 position;
    Vector3 spawnPosition;                     //復活する位置。
    Vector3 velocity;                          //移動の速度(重力を含む)。
    Vector3 lastPos;                           //前のフレームの位置(進めているか調べる用)。
    float stuckTimer = 0.0f;                   //進めない状態が続いた時間。
    Quaternion rotation;
    Player* player = nullptr;
    EnEnemyState state = enEnemyState_Idle;
    Vector3 toPlayer;                   //プレイヤーへの向き(水平、長さ1)。
    float distance = 0.0f;              //プレイヤーまでの距離。
    bool isDead = false;            //倒されたか。
    int maxHp = 3;
    int m_hp = maxHp;
    

    //ロボットごとに変える値。
    float moveSpeed = 400.0f;          //歩く速さ。
    //float moveSpeed = 0.0f;             //確認用。
    float sightRange = 1500.0f;         //この距離まで近づかれたら追いかけ始める。
    float giveUpRange = 2000.0f;        //この距離より遠くに行かれたら追跡をやめる(sightRangeより大きくする)。
    float loseTime = 3.0f;              //見失ってから、この秒数たったら元の場所に戻り始める。
    float loseTimer = 0.0f;
    float warpTime = 5.0f;              //戻る途中で、この秒数たっても元の場所に近づけなければワープする。
    float returnBestDist = 0.0f;        //戻る途中で、元の場所に一番近づけた距離。
    float returnStuckTimer = 0.0f;      //元の場所に近づけていない時間。
    Vector3 toSpawn;                    //元の場所への向き(水平、長さ1)。
    float attackRange = 120.0f;         //この距離まで近づいたら攻撃する。
    float attackInterval = 1.0f;        //攻撃の間隔(秒)。
    float attackTimer = 0.0f;
    int attackDamage = 10;              //1回の攻撃のダメージ。
    EnEnemyType enemyType = enEnemyType_Normal;
    float hitScale = 1.0f;
    bool isDormant = false;     //休止中か(ボスの起動前)。
};

