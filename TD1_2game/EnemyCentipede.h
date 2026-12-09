#pragma once
#include "Enemy.h"
#include "World.h"
#include "AttackShapes.h"   // AttackBox と当たり判定(他の敵と共通)
#include "Sound.h"
#include <deque>
#include <vector>

class Sound;

// ---- 描画用の情報 ----

enum class CentipedePartType { Head, Body, Tail };

// 体の1節(頭・体・しっぽ)
struct CentipedeSegmentDraw {
	Vector2 center;            // 中心(Y上向き)
	float angle;               // 画像(真上向き)を回す角度(ラジアン。反時計回りが正)
	CentipedePartType type;
};

// プレイヤーに触れているものの種類(接触ダメージの決め方に使う)
enum class CentipedeTouch {
	None,     // 触れていない
	Body,     // 体(ふつうの接触)
	Dash,     // 体当たり中の体(電気を帯びている)
	Minion,   // ザコ敵
};

// 体当たり・速いビームの予兆の線
struct CentipedeAimDraw {
	AttackBox box;
	bool isLocked;             // 向きを固定した(ここからは避けるだけ)
	bool isVisible;            // false のフレームは描画しない(点滅用)
};

// 下向きの広範囲ビーム。isFiring が false の間は予兆(当たり判定なし)
struct CentipedeBigBeamDraw {
	Rect rect;
	bool isFiring;
	bool isVisible;
};

struct Minion {
	Vector2 pos;        // 左上
	Vector2 size;       // サイズ
	Vector2 velocity;
	bool isOnGround;
	bool isRight;
	int turnTimer;      // 向きを変えるまでの残りフレーム
	int life;
};

// ムカデの敵。64x64 の節が連なっている(頭 + 体 × bodyCount + しっぽ)
//   移動: ∞の形に飛ぶ。体は頭が通った道をそのままたどる
//   攻撃: ①体当たり ②回りながらチャージ → 下向きの広範囲ビーム ③ザコ敵を出す ④速いビーム
//
// 他の敵と同じく【移動】と【攻撃】は分かれている
//   移動(Idle): 画面の中心を基準に∞を描く。画面が動いたら、ゆっくりついてくる
//   攻撃: 始めたときに場所を決めて、ワールド座標で行う
//
// pos_ / size_(Enemy)は頭を表す
class EnemyCentipede :
	public Enemy
{
public:
	static constexpr float kSegmentSize = 64.0f;     // 節の大きさ
	static constexpr int kDefaultBodyCount = 10;     // 体の節の数(頭としっぽは含まない)

	// position: 頭の左上 / bodyCount: 体の節の数(0以上。全体の節の数は bodyCount + 2)
	EnemyCentipede(Vector2 position, float hp, int graphHandle, int bodyCount = kDefaultBodyCount);

	// targetPos: プレイヤーの中心 / screenCenterX: 画面の中心のワールドX / screenHalfWidth: 画面の幅の半分
	// 毎フレーム呼ぶ
	void Move(const Vector2& targetPos, float screenCenterX, float screenHalfWidth);

	// 体の真ん中
	Vector2 BodyCenter() const { return { pos_.x + size_.x * 0.5f, pos_.y - size_.y * 0.5f }; }

	// ---- プレイヤーへの当たり判定 ----
	// 速いビームが当たったら true(当たったビームは消える)。接触ダメージは含まない
	bool HitsPlayer(const Rect& playerRect);
	// 体(つながっている節)かザコ敵に触れているものを返す。複数触れているときは Dash > Minion > Body の順で優先
	CentipedeTouch TouchesPlayer(const Rect& playerRect) const;
	// 広範囲ビームが当たっている間 true。damage に今フレームのダメージを足す(無敵時間とは関係なく毎フレーム入れる)
	bool HitsPlayerWithBigBeam(const Rect& playerRect, float& damage) const;

	// ---- 武器(ブーメラン)への当たり判定: 当たっているか調べるだけ(弾も消さず、ダメージも入れない)。電気ゲージ用 ----
	bool HitsWeapon(const Rect& weaponRect) const;

	// ---- ブーメランからの当たり判定(weaponRect: ブーメランの矩形) ----
	// つながっている節に重なっていれば true。当たった節の中心と、ダメージ倍率を返す(ダメージは呼ぶ側で入れる)
	bool FindBodyHit(const Rect& weaponRect, Vector2& hitCenter, float& damageRate) const;
	int DefeatMinions(const Rect& weaponRect);   // ザコ敵を倒す。倒した数を返す

	// ---- 描画用 ----
	void GetSegments(std::vector<CentipedeSegmentDraw>& out) const;   // しっぽ → 頭の順(この順に描くと頭が手前になる)
	void GetMinions(std::vector<Minion>& out) const;                    // ザコ敵
	void GetFastBeams(std::vector<AttackBox>& out) const;             // 速いビーム
	bool GetAimLine(CentipedeAimDraw& out) const;                     // 予兆の線があれば true
	bool GetBigBeam(CentipedeBigBeamDraw& out) const;                 // 広範囲ビーム(予兆を含む)があれば true
	bool IsElectrified() const;      // 電気を帯びている(体当たり中)。エフェクトを出すのに使う
	float ChargeRatio() const;       // 回転チャージの進み具合(0〜1)。チャージしていないときは 0
	bool IsTelegraphing() const;     // 攻撃の予兆中
	const char* StateName() const;   // デバッグ表示用
	int BodyCount() const { return bodyCount_; }
	int MinionCount() const { return static_cast<int>(minions_.size()); }

	// Soundのポインタを受け取る
	void SetSound(Sound* sound) { sound_ = sound; }

private:
	enum class State {
		Idle,           // ∞の形に移動
		DashCharge,     // ①体当たり: 溜め(終わり近くで向きを固定)
		Dash,           // ①体当たり: 突進
		CircleMove,     // ②回転: 円の開始位置へ移動
		CircleCharge,   // ②回転: だんだん速く回ってチャージ
		BigBeam,        // ②回転: 下向きの広範囲ビーム
		SummonCharge,   // ③ザコ敵: 溜め
		BeamCharge,     // ④速いビーム: 狙う(終わり近くで向きを固定)
		Recover,        // 攻撃後の硬直
	};

	enum class Attack { Dash, Circle, Summon, Beam };

	struct FastBeam {
		Vector2 center;
		Vector2 velocity;
		float angle;
		int life;
	};

	// 状態の開始
	void EnterIdle();
	void EnterRecover(int frames);
	void ChooseAttack();
	void StartDash();
	void StartCircle();
	void StartSummon();
	void StartBeam();

	// 毎フレームの処理
	void UpdateIdle();
	void UpdateDash();
	void UpdateMinions();
	void UpdateFastBeams();
	void SpawnMinions();
	void FireFastBeam();

	// 体
	Vector2 HeadCenter() const { return { pos_.x + size_.x * 0.5f, pos_.y - size_.y * 0.5f }; }
	void SetHeadCenter(const Vector2& c) { pos_ = { c.x - size_.x * 0.5f, c.y + size_.y * 0.5f }; }
	bool MoveHeadToward(const Vector2& target, float speed);   // 着いたら true
	void RecordTrail();       // 頭が通った道を記録する
	void UpdateSegments();    // 道に沿って、各節の位置を決める
	int SegmentCount() const { return bodyCount_ + 2; }
	Rect SegmentRect(int segment) const;
	float SegmentAngle(int segment) const;   // 節の向きから、画像を回す角度を求める

	// 移動
	Vector2 PathPoint(float t) const;       // ∞の道の上の点
	float NearestPathT(const Vector2& p) const;
	float ClampPathCenterX(float x) const;
	bool IsHeadOnScreen() const;

	Rect BigBeamRect() const;

	State state_ = State::Idle;
	int timer_ = 0;                  // 状態の残りフレーム(CircleCharge は経過フレーム)
	int bodyCount_;
	bool isFirstAction_ = true;      // 最初の行動かどうか(最初は必ず速いビーム)
	Attack lastAttack_ = Attack::Beam;

	Vector2 target_{};               // プレイヤーの中心(毎フレーム更新)
	float screenCenterX_ = 960.0f;
	float screenHalfWidth_ = 960.0f;

	// ∞の移動
	float pathT_ = 0.0f;
	float pathCenterX_ = 960.0f;
	bool isOnPath_ = false;          // 道に乗っているか(乗るまでは道へ向かう)

	// 体当たり
	Vector2 aimDir_{ -1.0f, 0.0f };  // 体当たり・速いビームの向き
	float dashRemaining_ = 0.0f;     // 突進の残り距離

	// 回転チャージ
	Vector2 circleCenter_{};
	float circleRadius_ = 0.0f;
	float circleAngle_ = 0.0f;

	std::deque<Vector2> trail_;      // 頭が通った道(先頭が新しい)
	std::vector<Vector2> segments_;  // 各節の中心(0 が頭、最後がしっぽ)
	std::vector<Minion> minions_;
	std::vector<FastBeam> fastBeams_;

	static constexpr float kGroundY = 0.0f;
	static constexpr float kSegmentSpacing = 56.0f;      // 節の中心の間隔(小さいほど詰まる)

	// ---- ブーメランのダメージ倍率(0 にすると、その部位は当たらない) ----
	static constexpr float kHeadDamageRate = 1.0f;
	static constexpr float kBodyDamageRate = 0.5f;
	static constexpr float kTailDamageRate = 0.5f;

	// ---- ∞の移動 ----
	static constexpr float kPathHalfWidth = 650.0f;
	static constexpr float kPathHalfHeight = 160.0f;
	static constexpr float kPathCenterY = 400.0f;
	static constexpr float kPathSpeed = 0.012f;          // ラジアン/フレーム(大きいほど速い)
	static constexpr float kReturnSpeed = 9.0f;          // 道へ戻る速さ
	static constexpr float kFollowSpeed = 4.0f;          // 画面が動いたときについてくる速さ
	static constexpr int kIdleMinFrames = 90;           // 攻撃までに移動する時間
	static constexpr int kIdleMaxFrames = 150;

	// ---- 行動の確率(重み) ----
	static constexpr int kDashWeight = 15;
	static constexpr int kCircleWeight = 15;
	static constexpr int kSummonWeight = 20;
	static constexpr int kBeamWeight = 30;

	// ---- ①体当たり ----
	static constexpr int kDashChargeFrames = 50;
	static constexpr int kDashLockFrames = 20;           // 溜めの最後のうち、向きを固定する時間(避ける猶予)
	static constexpr float kDashSpeed = 20.0f;
	static constexpr float kDashOvershoot = 400.0f;      // プレイヤーの位置を通り過ぎる距離
	static constexpr int kDashRecoverFrames = 30;

	// ---- ②回転チャージ → 広範囲ビーム ----
	static constexpr float kCircleMinRadius = 160.0f;
	static constexpr float kCircleMaxRadius = 200.0f;
	static constexpr float kCircleCenterY = 460.0f;
	static constexpr float kCircleMoveSpeed = 12.0f;
	static constexpr float kCircleStartSpeed = 0.01f;    // 回り始めの速さ(ラジアン/フレーム)
	static constexpr float kCircleEndSpeed = 0.22f;      // 回り終わりの速さ
	static constexpr int kCircleChargeFrames = 135;
	static constexpr int kBigBeamWarnFrames = 75;        // チャージの最後のうち、予兆を出す時間
	static constexpr int kBigBeamFrames = 90;
	static constexpr float kBigBeamWidth = 560.0f;
	static constexpr float kBigBeamDamagePerFrame = 0.75f;
	static constexpr int kCircleRecoverFrames = 30;
	static constexpr int kBlinkInterval = 6;

	// ---- ③ザコ敵 ----
	static constexpr int kSummonChargeFrames = 40;
	static constexpr int kSummonCount = 3;               // 1回に出す数
	static constexpr int kMinionMax = 9;                 // 同時に存在できる数
	static constexpr float kMinionSize = 48.0f;
	static constexpr float kMinionSpeed = 3.0f;
	static constexpr float kMinionGravity = 0.6f;
	static constexpr float kMinionMaxFallSpeed = 18.0f;
	static constexpr int kMinionTurnMinFrames = 120;
	static constexpr int kMinionTurnMaxFrames = 240;
	static constexpr int kMinionLifeFrames = 900;        // 消えるまで(15秒)
	static constexpr int kSummonRecoverFrames = 15;
	static constexpr bool minionIsRight = true;

	// ---- ④速いビーム ----
	static constexpr int kBeamChargeFrames = 30;
	static constexpr int kBeamLockFrames = 15;
	static constexpr float kFastBeamSpeed = 32.0f;
	static constexpr float kFastBeamLength = 128.0f;
	static constexpr float kFastBeamWidth = 32.0f;
	static constexpr int kFastBeamLife = 120;
	static constexpr int kBeamRecoverFrames = 20;

	static constexpr float kAimLineWidth = 4.0f;
	static constexpr float kAimLineLength = 1200.0f;

	Sound* sound_ = nullptr; // ポインタを保持

};