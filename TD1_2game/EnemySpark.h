#pragma once
#include "Enemy.h"
#include "World.h"
#include "AttackShapes.h"   // AttackCircle / AttackBox と当たり判定(雲の敵と共通)
#include "Sound.h"
#include <vector>

class Sound;

// ---- 描画用の情報 ----

// ビームの段階。Aim: 狙っている(細い線。プレイヤーを追う) / Locked: 向きを固定した(細い線・点滅) / Fire: 発射中(太い。当たり判定あり)
enum class BeamStage { Aim, Locked, Fire };

struct BeamDraw {
	AttackBox box;      // 起点から伸びる長方形(段階に合わせて幅が変わる)
	BeamStage stage;
	bool isVisible;     // false のフレームは描画しない(Locked の点滅用)
};

struct BeamNodeDraw {
	Vector2 center;
	float radius;
	bool isCharging;    // 貯めている最中(光らせるなど)
	bool isSpawning;    // 敵から飛び出している最中
};

struct HomingDraw {
	Vector2 center;
	float radius;
	float hpRatio;      // 残りの耐久値(0〜1)。色や大きさの変化に使える
};

// 杖(Lod)の描画用の情報。画像は先端が上向き(32x128)
struct StaffDraw {
	Vector2 center;     // 画像の中心(ワールド座標)
	Vector2 size;       // 画像の大きさ
	float angle;        // 先端が向いている角度(ラジアン。0 が右向き、反時計回りが正。Y上向きのワールド座標)
};

// プレイヤーに当たった攻撃の種類(同じフレームに複数当たったら、当たった種類がすべて true)
struct SparkHit {
	bool shot = false;     // 単発弾
	bool homing = false;   // 誘導弾
};

// 人型の敵(電気を操る。雲より弱い)
//   移動: 浮遊して、画面の中を自由に飛び回る。自分からは画面の外に出ない
//   攻撃: ①単発弾  ②ビーム  ③誘導弾
//
// 雲の敵と同じく【移動】と【攻撃】は完全に分かれている
//   移動(Idle): 画面の中を飛び回る。画面から置いていかれたら、ゆっくり戻ってくる(戻るまでは攻撃しない)
//   攻撃: その場(ビームだけは決まった高さ)でワールド座標に止まって行う。攻撃中は画面が動いてもついていかない
//
// ②ビーム: 敵の左右に起点を4個ずつ置く。起点の位置は、プレイヤーのブーメランの軌道をシミュレーションして決める
//   (プレイヤーが敵の真下から真上に投げたとき、ブーメランの軌道が起点を通る位置)。
//   ブーメランの動き(Weapon)を変えると、起点の位置も自動で追従する。
//   少し貯めたあと、生きている起点から、プレイヤーに向けてビームを1秒間撃つ。起点はブーメランを当てると壊れる。
//   ビームが当たっている間、プレイヤーは動けず、連続でダメージを受ける
class EnemySpark :
	public Enemy
{
public:
	EnemySpark(Vector2 position, Vector2 size, Vector2 velocity, float hp, int graphHandle);

	// targetPos: プレイヤーの中心 / screenCenter: 画面の中心(カメラの中心。ワールド座標) / screenHalfSize: 画面の幅・高さの半分
	// 毎フレーム呼ぶ。敵はこの画面の中に収まるように飛び回る
	void Move(const Vector2& targetPos, const Vector2& screenCenter, const Vector2& screenHalfSize);

	Vector2 BodyCenter() const { return { pos_.x + size_.x * 0.5f, pos_.y - size_.y * 0.5f }; }

	// ---- プレイヤーへの当たり判定 ----
	// 単発弾・誘導弾が当たったら true(当たった弾は消える)。接触ダメージは含まない
	// hit: どの攻撃が当たったか(ダメージは呼ぶ側で攻撃ごとに決める)
	bool HitsPlayer(const Rect& playerRect, SparkHit& hit);
	// ビームが当たっている間 true(その間、プレイヤーは動けない)。damage に今フレームのダメージ(当たっているビームの本数分)を足す
	// ※ビームは連続で当たるので、無敵時間とは関係なく毎フレーム入れる
	bool HitsPlayerWithBeam(const Rect& playerRect, float& damage);

	// ---- 武器(ブーメラン)への当たり判定: 当たっているか調べるだけ(弾も消さず、ダメージも入れない)。電気ゲージ用 ----
	bool HitsWeapon(const Rect& weaponRect) const;

	// ---- ブーメランからの当たり判定(weaponRect: ブーメランの矩形) ----
	int BreakBeamNodes(const Rect& weaponRect);   // ビームの起点を壊す。壊した数を返す(1回の飛行で何個でも壊せる)
	// 誘導弾にダメージ。phaseId はブーメランの「往路・復路」ごとに変わる番号(同じ往路・復路で2回当たらないようにする)
	// 壊れた数ではなく、当たった数を返す
	int DamageHoming(const Rect& weaponRect, int phaseId, float damage);

	// ---- 描画用 ----
	void GetBullets(std::vector<AttackBox>& out) const;
	void GetBeams(std::vector<BeamDraw>& out) const;
	void GetBeamNodes(std::vector<BeamNodeDraw>& out) const;
	void GetHoming(std::vector<HomingDraw>& out) const;
	StaffDraw GetStaff() const;             // 杖(見た目だけ。当たり判定はない)
	bool IsTelegraphing() const;            // 攻撃の予兆中(色を変えるなどに使う)
	const char* StateName() const;          // デバッグ表示用
	int HomingCount() const { return static_cast<int>(homing_.size()); }

	// Soundのポインタを受け取る
	void SetSound(Sound* sound) { sound_ = sound; }

private:
	enum class State {
		Idle,           // 飛び回る
		ShotCharge,     // ①単発弾: 溜め
		ShotRecover,    // ①単発弾: 撃った後の硬直
		BeamMove,       // ②ビーム: 決まった高さへ移動
		BeamSpawn,      // ②ビーム: 起点が敵から飛び出す
		BeamCharge,     // ②ビーム: 貯める(終わり近くで狙いを定めて固定)
		BeamFire,       // ②ビーム: 発射(1秒間)
		BeamRecover,    // ②ビーム: 撃った後の硬直
		HomingCharge,   // ③誘導弾: 溜め
		HomingRecover,  // ③誘導弾: 撃った後の硬直
	};

	struct Bullet {
		Vector2 center;
		Vector2 velocity;
		float angle;
		int life;
	};

	struct BeamNode {
		Vector2 pos;          // 今の位置(ワールド座標)
		Vector2 spawnFrom;    // 飛び出し始めた位置
		Vector2 target;       // 置く位置(ワールド座標。攻撃を始めたときに決めて動かさない)
		Vector2 lockedDir;    // 固定した発射の向き(長さ1)
		bool alive;
		bool locked;
	};

	struct Homing {
		Vector2 center;
		float hp;
		int lastHitPhase;     // 最後にブーメランが当たった「往路・復路」の番号
	};

	// 状態の開始
	void EnterIdle();
	void ChooseAttack();
	void StartShot();
	void StartBeam();
	void StartHoming();
	void FireBullet();
	void SpawnHoming();

	// 杖
	void UpdateStaff();                       // 毎フレーム、攻撃の状態に合わせて杖を動かす
	Vector2 StaffPivot() const;               // 手(杖を持つ位置)
	Vector2 StaffTip() const;                 // 杖の先端(弾・誘導弾・ビームの起点はここから出る)
	float StaffAimAngle() const;              // 手からプレイヤーへの向き

	// 毎フレームの処理
	void UpdateBullets();
	void UpdateHoming();
	void Fly();
	void PickFlyTarget();
	bool MoveToPoint(const Vector2& targetCenter, float speed);   // 本体を指定の位置へ(着いたら true)
	void GetBounds(float& minX, float& maxX, float& minY, float& maxY) const;   // 本体の中心が動ける範囲(画面の中)
	bool IsInsideBounds() const;
	void SetCenter(const Vector2& c) { pos_ = { c.x - size_.x * 0.5f, c.y + size_.y * 0.5f }; }

	// ビーム
	void ComputeBeamLayout();                 // ブーメランの軌道から、起点の位置を決める
	void BuildBeamNodes();
	int AliveNodeCount() const;
	bool MakeBeamBox(const BeamNode& node, bool firing, AttackBox& out) const;
	void ClearBeamNodes();

	State state_ = State::Idle;
	int timer_ = 0;                     // 状態の残りフレーム(状態によっては経過フレーム)
	bool isFirstAction_ = true;         // 最初の行動かどうか(最初は必ず単発弾)

	Vector2 target_{};                  // プレイヤーの中心(毎フレーム更新)
	Vector2 screenCenter_{};            // 画面の中心(毎フレーム更新)
	Vector2 screenHalfSize_{ 960.0f, 540.0f };

	// 飛び回る動き
	Vector2 flyTarget_{};
	bool hasFlyTarget_ = false;
	int waitTimer_ = 0;                 // 目標に着いたあと、少し浮かんで待つ
	float bobPhase_ = 0.0f;             // ふわふわ上下する位相
	float lastBob_ = 0.0f;

	// 杖
	float staffAngle_ = 1.3f;           // 先端の向き(ラジアン。kStaffRestAngle と同じ)
	Vector2 staffHand_{ 72.0f, -16.0f };  // 本体の中心から手までの位置(kStaffHandX/Y と同じ)
	float staffPush_ = 0.0f;            // 杖を向いている方向へ押し出している量(突き出し。マイナスは引いている)
	float staffSpinSpeed_ = 0.0f;       // ビームの貯め中に回す速さ(ラジアン/フレーム)
	bool staffLocked_ = false;          // ビームの向きを固定して、杖を止めたか
	float staffHoldAngle_ = 0.0f;       // 固定した杖の向き

	std::vector<Bullet> bullets_;
	std::vector<Homing> homing_;

	// ビーム
	std::vector<Vector2> beamOffsets_;  // 起点の位置(x: 敵の中心からの左右の距離 / y: ワールド座標の高さ)。右側は左右反転して置く
	float beamHeightY_ = 0.0f;          // ビームのとき、敵が止まる高さ(中心のY)
	float beamOriginX_ = 0.0f;          // 起点を置くときの、敵の中心X(攻撃を始めたときに決めて動かさない)
	std::vector<BeamNode> beamNodes_;

	static constexpr float kGroundY = 0.0f;                      // 地面の高さ(Y上向き)

	// ---- 画面・飛び回る動き ----
	static constexpr float kScreenMargin = 40.0f;                // 画面の端からあける余白
	static constexpr float kFloatMinHeight = 40.0f;              // 地面からの最低の高さ(足元と地面のあいだ)
	static constexpr float kFlySpeed = 3.5f;                     // 飛び回る速さ(プレイヤーの走る速さ5より遅い)
	static constexpr float kFollowSpeed = 4.0f;                  // 画面から置いていかれたとき、戻ってくる速さ
	static constexpr float kSteer = 0.05f;                       // 速度の変わりやすさ(小さいほどふわっと動く)
	static constexpr float kSlowRadius = 120.0f;                 // 目標のこの距離内に入ったら減速
	static constexpr float kFlyArrive = 30.0f;                   // 目標にこれだけ近づいたら「着いた」とみなす
	static constexpr float kMinHop = 250.0f;                     // 次の目標は、いまの位置からこれ以上離す
	static constexpr int kWaitMinFrames = 20;                    // 目標に着いたあと浮かんで待つ時間
	static constexpr int kWaitMaxFrames = 70;
	static constexpr float kBobAmp = 5.0f;                       // ふわふわ上下する大きさ(px)
	static constexpr float kBobSpeed = 0.07f;                    // ふわふわ上下する速さ(ラジアン/フレーム)

	// ---- 行動 ----
	static constexpr int kIdleMinFrames = 120;                   // 攻撃までに飛び回る時間
	static constexpr int kIdleMaxFrames = 200;
	static constexpr int kShotChance = 40;                       // 行動の確率(%)。①単発弾
	static constexpr int kBeamChance = 30;                       // ②ビーム(残りが③誘導弾)

	// ---- ①単発弾(雲と同じ) ----
	static constexpr int kShotChargeFrames = 30;
	static constexpr int kShotRecoverFrames = 35;
	static constexpr float kBulletSpeed = 12.0f;
	static constexpr float kBulletLength = 96.0f;
	static constexpr float kBulletWidth = 32.0f;
	static constexpr int kBulletLife = 360;

	// ---- ②ビーム ----
	static constexpr int kBeamNodesPerSide = 4;                  // 敵の左右それぞれの起点の数
	static constexpr float kPlayerCenterY = 32.0f;               // プレイヤーが地面に立っているときの中心の高さ(ブーメランの軌道の出発点)
	static constexpr float kBeamPathStart = 0.10f;               // 起点を置く範囲: 折り返し地点から戻るまでの軌道のうち、
	static constexpr float kBeamPathEnd = 0.60f;                 // この割合(0〜1)の範囲に等間隔で置く
	static constexpr float kBeamNodeRadius = 32.0f;              // 起点の大きさ(ブーメランが当たる範囲)
	static constexpr float kBeamMoveSpeed = 8.0f;                // ビームの高さへ移動する速さ
	static constexpr int kBeamSpawnFrames = 30;                  // 起点が飛び出す時間
	static constexpr int kBeamChargeFrames = 180;                // 貯める時間(3秒)。この間にブーメランで起点を壊せる
	static constexpr int kBeamAimFrames = 70;                    // 貯める最後のうち、狙いの線を出す時間
	static constexpr int kBeamLockFrames = 25;                   // 貯める最後のうち、向きを固定して点滅する時間(避ける猶予)
	static constexpr int kBeamFireFrames = 60;                   // 発射する時間(1秒)
	static constexpr int kBeamRecoverFrames = 40;                // 撃った後の硬直
	static constexpr float kBeamWidth = 64.0f;                   // 発射中のビームの太さ
	static constexpr float kBeamAimWidth = 4.0f;                 // 狙いの線の太さ
	static constexpr float kBeamLength = 2600.0f;                // ビームの長さの上限(地面で止まる)
	static constexpr float kBeamDamagePerFrame = 0.12f;          // 1本が当たっている間の、1フレームあたりのダメージ
	static constexpr int kBeamBlinkInterval = 3;                 // 向きを固定した線の点滅の間隔(フレーム)

	// ---- ③誘導弾 ----
	static constexpr int kHomingChargeFrames = 40;
	static constexpr int kHomingRecoverFrames = 30;
	static constexpr float kHomingSpeed = 3.0f;                  // 誘導弾の速さ(プレイヤーの走る速さ5より少し遅い)
	static constexpr float kHomingRadius = 32.0f;                // 誘導弾の半径
	static constexpr float kHomingHp = 6.0f;                    // 耐久値(ブーメランの1回のダメージは2、復路は3)
	static constexpr int kHomingMax = 3;                         // 同時に存在できる数(これ以上は撃たない)

	// ---- 杖(Lod) ----
	static constexpr float kStaffWidth = 32.0f;                  // 杖の画像の大きさ
	static constexpr float kStaffHeight = 128.0f;
	static constexpr float kStaffGripRatio = 0.65f;              // 持つ位置: 先端から、画像の高さのこの割合(0.5 で真ん中、大きいほど下)
	static constexpr float kStaffHandX = 72.0f;                  // 構えているときの手の位置(本体の中心から。右手に持つ)
	static constexpr float kStaffHandY = -16.0f;
	static constexpr float kStaffRestAngle = 1.3f;               // 構えの角度(約75度。ほぼ真上で、少し右へ倒す)
	static constexpr float kStaffSwayAmp = 0.06f;                // 飛んでいるときの、杖のゆらゆら(ラジアン)
	static constexpr float kStaffAngleEase = 0.15f;              // 杖の角度が目標へ近づく速さ(大きいほど速い)
	static constexpr float kStaffHandEase = 0.15f;               // 手の位置が目標へ近づく速さ
	static constexpr float kStaffPushEase = 0.22f;               // 突き出し・引きが戻る速さ
	static constexpr float kStaffPullBack = 14.0f;               // ①単発弾の溜めで、杖を引く量(px)
	static constexpr float kStaffThrust = 30.0f;                 // 撃つ瞬間に、杖を突き出す量(px)
	static constexpr int kStaffHoldFrames = 14;                  // 突いたあと、その形のまま止まるフレーム数
	static constexpr float kStaffRaiseHandX = 36.0f;             // ②ビーム: 杖を頭の上に掲げるときの手の位置
	static constexpr float kStaffRaiseHandY = 70.0f;
	static constexpr float kStaffSpinMin = 0.10f;                // ②ビーム: 回し始めの速さ(ラジアン/フレーム)
	static constexpr float kStaffSpinMax = 0.45f;                // ②ビーム: 固定する直前の速さ
	static constexpr float kStaffLockEase = 0.45f;               // ②ビーム: 固定の瞬間に、プレイヤーへ向く速さ(大きいほどピタッと止まる)
	static constexpr float kStaffCircleLaps = 2.0f;              // ③誘導弾: 円を描く回数
	static constexpr float kStaffCircleTilt = 0.45f;             // ③誘導弾: 円の大きさ(杖を左右に倒す角度)
	static constexpr float kStaffCircleRadius = 28.0f;           // ③誘導弾: 円の大きさ(手を上下に動かす量)
	static constexpr float kStaffCircleHandX = 50.0f;            // ③誘導弾: 円を描くときの手の位置
	static constexpr float kStaffCircleHandY = 30.0f;
	static constexpr int kStaffHomingAimFrames = 8;              // ③誘導弾: 溜めの最後のうち、プレイヤーへ杖を向ける時間

	// ---- 移動の共通 ----
	static constexpr float kArriveDistance = 3.0f;               // これ以内なら「着いた」とみなす
	static constexpr float kApproachGain = 0.08f;                // 目標に近づくほど遅くする割合
	static constexpr float kMinApproachStep = 1.5f;              // 近づいたときの最低速度

	Sound* sound_ = nullptr; // ポインタを保持

};