#pragma once
class Player : public IGameObject
{
public:
	Player();
	~Player();
	bool Start();
	void Update();
	void Rotation();
	void Move();
	void ManageState();
	void PlayAnimation();
	void Render(RenderContext& rc);
	void Damage(int damage);

	ModelRender modelRender;
	Vector3 position;
	enum EnAnimationClip {
		enAnimationClip_Idle,
		enAnimationClip_Walk,
		enAnimationClip_Jump,
		enAnimationClip_run,
		enAnimationClip_Num,
	};
	AnimationClip animationClips[enAnimationClip_Num];		//アニメーションクリップ。
	CharacterController characterController;  //キャラクターコントローラー。
	Vector3 moveSpeed;
	Quaternion rotation;
	int playerState = 0;
	bool dashState = false;
	const int maxHp = 100;  //HPの最大値。
	int hp = maxHp;
	int emeraldCount = 0;
};

