#pragma once
#include "Vector2.h"
#include "Camera.h"
#include "Weapon.h"
#include "Pad.h"

enum Actions {
	NONE = 0,
	ATTACK = 1,
	DEFENCE = 2
};
class Camera;

class Player {
public:

	Player(Vector2 position, Vector2 speed, Vector2 range, float hp, Camera* camera, int graphHandle);
	void Jump(const char* keys, const char* preKeys, Vector2& speed);
	void UpdateGravity();
	void Move(const char* keys, const char* preKeys, Vector2 speed, Pads* pad);
	bool PressMove();
	void ClampX(float minX, float maxX); // プレイヤーの行動範囲のX座標
	void Show();
	void UpdateAttack(Vector2& mouseDirection);//毎フレーム1回呼ぶ。攻撃ボタンを押した瞬間にブーメランを投げる状態にする
	/*bool Defence();*/
	void Damage(float amount);
	bool SetSingleAttack(bool isSingleAttack);//単発攻撃の状態を設定(キャッチされたら false に戻す)
	void CalcAimDirection(Vector2& direction) const;//狙う方向を求めるだけ(デバッグ表示なし。予測線用)
	void GetCursorDirection(Vector2& mouseDirection);//プレイヤーの向いてる方向をマウスカーソルを追尾する関数
	bool WeaponHit();//自傷で吹っ飛ぶ時の、ヒット処理
	void Heal(float amount);

	Vector2 Pos();//場所確認
	Vector2 Size();//大きさ確認
	Vector2* Velocity();//速度確認
	float JumpCount();//ジャンプ回数確認
	bool isJump();//ジャンプ確認
	float HP();//HP確認
	float HPMax();//HPMax確認
	float DashCoolTimer();//ダッシュクールタイム確認
	float DashCoolTimerMax();//ダッシュクールタイム上限確認
	int AttackFrame();//攻撃タイマー確認
	int GameOverFrame();//ゲームオーバーフレーム確認
	bool isRight();//向き確認
	bool isSingleAttack();//単発攻撃確認
	bool isAttack();//攻撃確認
	bool isDash();//ダッシュ確認

	const int& GraphHandle() const { return graphHandle_; }

private:
	Vector2 pos_{};
	Vector2 size_{};
	Vector2 velocity_{};
	Vector2 acceleration_{};

	int graphHandle_{};

	Camera* camera_{};

	float hp_{};
	float maxHp_{};   // 最大HP(回復の上限)

	float jumpCount_{};

	// ダッシュの変数
	float dashTimer_{};
	float dashDuration_{};
	float dashCoolTimer_{};
	float dashCoolTimerMax_ = 120;
	bool isPressDash_{};
	bool isDash_{};
	bool isDashCoolTime_{};

	bool isJump_ = false;
	bool prevAttackPressed_ = false;//前フレームで攻撃ボタンが押されていたか(押した瞬間の検出用)
	bool isSingleAttack_ = false;
	bool isRight_ = false;//右向いてるかどうか　true:右向き false:左向き

	bool isAwayAttackWeapon_ = false;//プレイヤー自身の攻撃がプレイヤーから離れたら検知する
	bool isHitAttackWeapon_ = false;//プレイヤー自身の攻撃がプレイヤーに接触したら検知する
	int attackFrame_{};//攻撃中のフレーム数をカウントする変数

	float gameOverFrame_{};

	int preLx_ = 0;

	// 重力は acceleration_.y(一定)
	static constexpr float kMaxFallSpeed = 25.0f;      // 落ちる速さの上限(これ以上は速くならない)
};