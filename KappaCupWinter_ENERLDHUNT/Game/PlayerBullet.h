#pragma once

//プレイヤーが撃った弾の見た目(曳光弾)。ダメージの判定はWeapon::Shootで済んでいる。
class PlayerBullet : public IGameObject
{
public:
    PlayerBullet();
    ~PlayerBullet();
    bool Start();
    void Update();
    void Render(RenderContext& rc);

    //NewGOしたあと(Startの前)に呼ぶ。distanceは、当たる所までの距離。
    void Setup(const Vector3& start, const Vector3& direction, float distance);

private:
    ModelRender modelRender;
    Quaternion rotation;
    Vector3 startPos;                   //発射位置(銃口)。
    Vector3 dir;                        //飛ぶ向き(長さ1)。
    float maxLength = 0.0f;             //当たる所までの距離。
    const float halfLength = 20.0f;     //弾の長さの半分(モデルに合わせた値)。
    float traveled = 0.0f;              //進んだ距離(弾の中心)。
    const float speed = 4000.0f;        //弾の速さ(cm/秒)。
};
