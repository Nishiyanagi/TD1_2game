#pragma once
#include "Vector2.h"
#include "Sound.h"
#include <vector>

class Weapon
{
public:
	enum class Phase {
		Idle,    // 投げていない
		Out,     // 往路(弧を描いて飛んでいく)
		Return,  // 復路(プレイヤーへ戻ってくる)
	};

	Weapon(Vector2 pos, Vector2 size, Vector2 velocity, int graphHandle);

	// ---- ブーメラン ----
	// originCenter: 投げる位置(プレイヤーの中心) / direction: 狙う方向(長さは何でもよい)
	void Throw(const Vector2& originCenter, const Vector2& direction, bool isRight);
	// UpdateBoomerang はそのまま
	// 毎フレーム呼ぶ。playerCenter は復路の目標。キャッチした「そのフレームだけ」true を返す
	bool UpdateBoomerang(const Vector2& playerCenter);
	// 今投げたときの軌道(往路の直線 + 折り返しのカーブの途中まで)を、点の位置で返す(予測線用)
	// 実際に投げる処理と同じ計算を、コピーした Weapon で動かして求める(Weapon の動きを変えると自動で追従する)
	// 復路はプレイヤーの位置で変わるので、プレイヤーは動かないものとして、カーブの途中までだけ計算する
	// spacing: 点の間隔(px) / out: 点の中心の座標(出発点は含まない)
	void PredictTrajectory(const Vector2& playerCenter, const Vector2& direction, bool isRight, float spacing, std::vector<Vector2>& out) const;

	bool IsFlying() const { return phase_ != Phase::Idle; }
	bool IsReturning() const { return phase_ == Phase::Return; }
	const int& GraphHandle() const { return graphHandle_; }

	// ---- 電気ゲージ ----
	// 敵の攻撃に当たるとゲージが溜まり、最大になると「帯電」状態になって攻撃力が上がる。
	// 下の数値はゲームの途中でも書き換えられる(例: weapon->electric.gaugeMax = 150.0f;)
	// 初期値を変えたいときは、ここの = の右側を書き換える
	struct ElectricSettings {
		float gaugeMax = 100.0f;         // ゲージの最大値
		float chargePerHit = 2.0f;       // 当たっている間、1回(間隔ごと)に溜まる量。連続で溜まる前提なので少なめ
		float damageMultiplier = 2.0f;   // 帯電中の攻撃力の倍率
		int chargedFrames = 600;         // 帯電が続くフレーム数(600 = 10秒。終わるとゲージは0に戻る)
		int hitIntervalFrames = 3;       // 当たっている間、何フレームごとに溜まるか(1以下なら毎フレーム溜まる)
	};
	ElectricSettings electric;

	// 敵の攻撃が武器に当たっている間、毎フレーム呼ぶ。ゲージが溜まったら true(飛んでいない・帯電中・間隔の途中は溜まらず false)
	bool AddElectric();
	bool IsCharged() const { return isCharged_; }                  // 帯電中か
	float ElectricGauge() const { return electricGauge_; }         // 今のゲージの量
	float ElectricRatio() const;                                   // ゲージの割合(0.0〜1.0。UIのバー用)
	int ChargedFramesLeft() const { return chargedFramesLeft_; }   // 帯電の残りフレーム
	// 与えるダメージにかける倍率(帯電中は electric.damageMultiplier、ふだんは 1.0)
	float DamageMultiplier() const { return isCharged_ ? electric.damageMultiplier : 1.0f; }

	Vector2 Pos();//場所確認
	Vector2 Size();//大きさ確認
	Vector2 Velocity();//速度確認	
	bool IsActive();//アクティブ確認

	// Soundのポインタを受け取る
	void SetSound(Sound* sound) { sound_ = sound; }

private:
	Vector2 CenterToPos(const Vector2& center) const;
	float DecideTurnDir(const Vector2& playerCenter) const;   // 折り返しで曲がる向きを決める(+1: 左回り / -1: 右回り)
	void StepReturn(float stepLen, const Vector2& target);     // 復路を stepLen だけ進める(向きを少しずつ target へ回す)
	void UpdateElectric();                                    // 電気ゲージの時間経過(帯電の残り時間・溜まる間隔)。毎フレーム呼ぶ

	Vector2 pos_{};   // 左上(Y上向き)
	Vector2 leftPos_{};   // 左上(Y上向き)
	Vector2 size_{};
	Vector2 velocity_{};
	bool isActive_ = false;
	bool isRight_ = true; // 投げたときのプレイヤーの向き

	int graphHandle_{};


	// ブーメラン用
	Phase phase_ = Phase::Idle;
	float speed_ = 0.0f;          // 今の速さ(px/フレーム)。投げた直後が最大で、少しずつ遅くなる
	Vector2 origin_{};            // 投げた位置(中心)
	Vector2 apex_{};              // 折り返し地点(中心)
	Vector2 dir_{ 1.0f, 0.0f };   // 正規化した投げ方向
	Vector2 retPos_{};            // 復路の現在位置(中心。反動のずれは含まない)
	float heading_ = 0.0f;        // 復路の進行方向(ラジアン)
	float turnDir_ = 1.0f;        // 折り返しで曲がる向き(+1: 左回り / -1: 右回り)。復路に入るときに1回だけ決める
	int returnFrames_ = 0;        // 復路に入ってからの経過フレーム
	Vector2 recoilOffset_{};      // 敵に当たった反動で、本来の軌道からずれている量
	Vector2 recoilVel_{};         // 反動の速度
	float outTravelled_ = 0.0f;   // 往路(今の直線)で進んだ距離(px)
	float outLength_ = 0.0f;      // 往路(今の直線)の長さ(px)。地面で跳ね返ると、残りの距離になる
	bool touchingGround_ = false; // 前フレームで地面に触れていたか

	// 電気ゲージ用
	float electricGauge_ = 0.0f;      // 今のゲージの量
	bool isCharged_ = false;          // 帯電中か
	int chargedFramesLeft_ = 0;       // 帯電の残りフレーム
	int electricHitCooldown_ = 0;     // 次にゲージが溜まるまでの残りフレーム

	static constexpr float kPreviewTurnAngle = 4.5f;  // 予測線: 折り返してから、向きがこれだけ(ラジアン)変わるところまで描く(4.5 で約3/4周)
	static constexpr int kPreviewMaxFrames = 200;     // 予測線: 計算するフレーム数の上限(安全装置)

	static constexpr float kStartSpeed = 24.0f;    // 投げた直後の速さ(px/フレーム)
	static constexpr float kMinSpeed = 14.0f;      // これ以下には遅くならない速さ(px/フレーム)
	static constexpr float kDeceleration = 0.1f;   // 1フレームごとに遅くなる量(px/フレーム)
	static constexpr float kRange = 300.0f;      // 飛ぶ距離
	static constexpr float kTurnRadius = 160.0f; // 折り返しの丸さ(曲がる半径px。大きいほど大きく丸く曲がる)
	static constexpr float kMinTurnRadius = 12.0f; // プレイヤーのすぐ近くで曲がるときの、半径の下限
	static constexpr float kCommitAngle = 2.4f;    // プレイヤーがこれ以上後ろ(ラジアン)にいる間は、決めた向きで曲がり続ける
	static constexpr int kMaxReturnFrames = 600;   // 復路がこれ以上続いたら、強制的にキャッチ(安全装置)
	static constexpr float kCatchDistance = 32.0f; // 復路でこの距離まで近づいたらキャッチ
	static constexpr float kGroundY = 0.0f;           // 地面の高さ(Y上向き)
	static constexpr float kRecoilSpeed = 16.0f;      // 敵に当たったときの反動の初速
	static constexpr float kRecoilDamping = 0.78f;    // 反動の速度の減衰(小さいほどすぐ止まる)
	static constexpr float kRecoilSpring = 0.9f;      // ずれが軌道へ戻る強さ(小さいほど早く戻る)
	static constexpr float kGroundHop = 14.0f;        // 復路で地面に触れたときの跳ね上がり
	static constexpr float kHorizontalBulgeThreshold = 0.3f; // 投げた方向が横寄りか上下寄りかの境目(垂直方向のX成分の大きさ)

	Sound* sound_ = nullptr; // ポインタを保持
};