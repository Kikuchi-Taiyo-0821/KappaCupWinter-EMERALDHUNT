#pragma once
class Enemy;
class Game;
class Player;

//遠距離型ロボットの弾。赤い範囲の中にいる全員にダメージを与える。
class EnemyBullet : public IGameObject
{
public:
    EnemyBullet();
    ~EnemyBullet();
    bool Start();
    void Update();
    void Render(RenderContext& rc);

    //NewGOしたあと(Startの前)に呼ぶ。
    void Setup(const Vector3& start, const Vector3& direction, float width, float length,
        Enemy* shooter, Game* gameObj);

private:
    bool IsInLane(const Vector3& target, float targetRadius, float from, float to) const;
    void CheckHit(float from, float to);

    static const int maxEnemy = 64;

    ModelRender modelRender;
    Player* player = nullptr;
    Game* game = nullptr;
    Enemy* owner = nullptr;             //撃った本人(当たらない)。
    Vector3 startPos;                   //発射位置(銃口)。
    Vector3 dir;                        //飛ぶ向き(水平、長さ1)。
    float halfWidth = 70.0f;            //赤い範囲の半分の幅。
    float maxLength = 1800.0f;          //赤い範囲の長さ。
    float traveled = 0.0f;              //進んだ距離。
    float speed = 1500.0f;              //弾の速さ。
    const float muzzleHeight = 110.0f;  //銃口の地面からの高さ(モデルに合わせた値)。
    int playerDamage = 20;
    int enemyDamage = 3;
    bool hitPlayer = false;
    bool hitEnemy[maxEnemy] = {};       //敵ごとに1回だけ当てる。
};