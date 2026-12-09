#include "EnemySpark.h"
#include "Weapon.h"      // ビームの起点を、ブーメランの軌道から決めるために使う
#include "Random.h"
#include <math.h>

namespace {
	constexpr float kPi = 3.14159265f;

	// 軌道のシミュレーションに使うブーメランの大きさ(ゲームの武器の大きさに合わせる)
	constexpr float kProbeWeaponSize = 48.0f;

	float Clamp(float value, float min, float max)
	{
		if (value < min) { return min; }
		if (value > max) { return max; }
		return value;
	}

	Vector2 Normalized(const Vector2& v, const Vector2& fallback)
	{
		const float len = sqrtf(v.x * v.x + v.y * v.y);
		if (len < 0.0001f) { return fallback; }
		return { v.x / len, v.y / len };
	}

	// 角度を -π〜π にそろえる
	float WrapAngle(float a)
	{
		while (a > kPi) { a -= 2.0f * kPi; }
		while (a < -kPi) { a += 2.0f * kPi; }
		return a;
	}

	// 角度を、近い回り方で目標へ rate(0〜1)の割合だけ近づける
	float ApproachAngle(float current, float target, float rate)
	{
		return WrapAngle(current + WrapAngle(target - current) * rate);
	}
}

EnemySpark::EnemySpark(Vector2 position, Vector2 size, Vector2 velocity, float hp, int graphHandle)
	: Enemy{ position, size, velocity, hp, graphHandle }
{
	ComputeBeamLayout();
	EnterIdle();
	hp_ = maxHp_ = hp;
}

// ------------------------------------------------------------
// ビームの起点の位置(ブーメランの軌道から決める)
// ------------------------------------------------------------

void EnemySpark::ComputeBeamLayout()
{
	// プレイヤーが敵の真下(地面)に立って、真上へ投げたときのブーメランの軌道を、Weapon で実際に動かして記録する。
	// Weapon の動き(速さ・半径・飛距離など)を変えると、この軌道も変わり、起点の位置も自動で追従する。
	Weapon probe(Vector2(0.0f, 0.0f), Vector2(kProbeWeaponSize, kProbeWeaponSize), Vector2(5.0f, 5.0f), 0);
	const Vector2 origin(0.0f, kPlayerCenterY);   // プレイヤーの中心(x=0 が敵の真下)
	probe.Throw(origin, Vector2(0.0f, 1.0f), true);

	std::vector<Vector2> path;
	int apexIndex = -1;
	for (int i = 0; i < 1000; ++i) {
		const bool caught = probe.UpdateBoomerang(origin);
		const Vector2 p = probe.Pos();   // 左上
		path.push_back(Vector2(p.x + kProbeWeaponSize * 0.5f, p.y - kProbeWeaponSize * 0.5f));
		if (apexIndex < 0 && probe.IsReturning()) { apexIndex = i; }
		if (caught) { break; }
	}

	beamOffsets_.clear();

	if (apexIndex < 0 || static_cast<int>(path.size()) - apexIndex < 4) {
		// 軌道が取れなかったときの予備(左に大きな円を描く形)
		beamHeightY_ = 340.0f;
		for (int k = 0; k < kBeamNodesPerSide; ++k) {
			const float a = kPi * (0.4f + 1.2f * k / (kBeamNodesPerSide - 1));
			beamOffsets_.push_back(Vector2(-240.0f + cosf(a) * 240.0f, 340.0f + sinf(a) * 240.0f));
		}
		return;
	}

	// 折り返し地点(敵が止まる高さ)
	beamHeightY_ = path[apexIndex].y;

	// 折り返し地点から戻るまでの軌道の長さ(弧長)
	std::vector<float> length(path.size(), 0.0f);
	for (size_t i = static_cast<size_t>(apexIndex) + 1; i < path.size(); ++i) {
		const float dx = path[i].x - path[i - 1].x;
		const float dy = path[i].y - path[i - 1].y;
		length[i] = length[i - 1] + sqrtf(dx * dx + dy * dy);
	}
	const float total = length.back();

	// 軌道のうち kBeamPathStart〜kBeamPathEnd の範囲に、等間隔で起点を置く
	for (int k = 0; k < kBeamNodesPerSide; ++k) {
		const float ratio = (kBeamNodesPerSide <= 1) ? kBeamPathStart
			: kBeamPathStart + (kBeamPathEnd - kBeamPathStart) * k / (kBeamNodesPerSide - 1);
		const float want = total * ratio;

		size_t i = static_cast<size_t>(apexIndex) + 1;
		while (i + 1 < path.size() && length[i] < want) { ++i; }
		const float seg = length[i] - length[i - 1];
		const float r = (seg > 0.0001f) ? Clamp((want - length[i - 1]) / seg, 0.0f, 1.0f) : 0.0f;
		const Vector2 p = Vector2(path[i - 1].x + (path[i].x - path[i - 1].x) * r,
			path[i - 1].y + (path[i].y - path[i - 1].y) * r);
		beamOffsets_.push_back(Vector2(p.x - origin.x, p.y));
	}
}

void EnemySpark::BuildBeamNodes()
{
	beamNodes_.clear();
	const Vector2 from = StaffTip();   // 杖の先端から飛び出す

	// 左右に同じ数ずつ。右側は、左側を左右反転した位置(ブーメランの軌道を鏡に映した形)
	for (int side = 0; side < 2; ++side) {
		for (const Vector2& offset : beamOffsets_) {
			const float dx = (side == 0) ? offset.x : -offset.x;
			BeamNode node;
			node.pos = from;
			node.spawnFrom = from;
			node.target = Vector2(beamOriginX_ + dx, offset.y);
			node.lockedDir = Vector2(0.0f, -1.0f);
			node.alive = true;
			node.locked = false;
			beamNodes_.push_back(node);
		}
	}
}

int EnemySpark::AliveNodeCount() const
{
	int count = 0;
	for (const BeamNode& node : beamNodes_) {
		if (node.alive) { ++count; }
	}
	return count;
}

void EnemySpark::ClearBeamNodes()
{
	beamNodes_.clear();
}

bool EnemySpark::MakeBeamBox(const BeamNode& node, bool firing, AttackBox& out) const
{
	if (!node.alive) { return false; }

	// 向きを固定するまでは、プレイヤーを追う(狙いの線)
	const Vector2 dir = node.locked
		? node.lockedDir
		: Normalized(Vector2(target_.x - node.pos.x, target_.y - node.pos.y), Vector2(0.0f, -1.0f));

	// ビームは地面で止まる
	float length = kBeamLength;
	if (dir.y < -0.0001f) {
		const float toGround = (kGroundY - node.pos.y) / dir.y;
		if (toGround < length) { length = toGround; }
	}
	if (length < 1.0f) { return false; }

	out.center = Vector2(node.pos.x + dir.x * length * 0.5f, node.pos.y + dir.y * length * 0.5f);
	out.size = Vector2(length, firing ? kBeamWidth : kBeamAimWidth);
	out.angle = atan2f(dir.y, dir.x);
	return true;
}

// ------------------------------------------------------------
// 毎フレームの更新
// ------------------------------------------------------------

void EnemySpark::Move(const Vector2& targetPos, const Vector2& screenCenter, const Vector2& screenHalfSize)
{
	target_ = targetPos;
	screenCenter_ = screenCenter;
	screenHalfSize_ = screenHalfSize;

	UpdateBullets();
	UpdateHoming();

	switch (state_) {
	case State::Idle:
		Fly();   // 【移動】
		--timer_;
		if (timer_ <= 0 && IsInsideBounds()) { ChooseAttack(); }   // 画面の外に置いていかれている間は攻撃しない
		break;

		// ---- ①単発弾(その場で止まって撃つ) ----
	case State::ShotCharge:
		--timer_;
		if (timer_ <= 0) {
			FireBullet();
			// 攻撃のSE
			if (sound_) {
				sound_->PlaySE(SE::BossBeam);
			}
			state_ = State::ShotRecover;
			timer_ = kShotRecoverFrames;
		}
		break;

	case State::ShotRecover:
		--timer_;
		if (timer_ <= 0) { EnterIdle(); }
		break;

		// ---- ②ビーム ----
	case State::BeamMove:
	{
		// プレイヤーの真上(ブーメランの軌道で決まる高さ)へ移動する
		float minX, maxX, minY, maxY;
		GetBounds(minX, maxX, minY, maxY);
		const float destX = Clamp(beamOriginX_, minX, maxX);

		if (MoveToPoint(Vector2(destX, beamHeightY_), kBeamMoveSpeed)) {
			beamOriginX_ = BodyCenter().x;   // プレイヤーの真上に着いた位置を基準にして起点を置く
			BuildBeamNodes();
			state_ = State::BeamSpawn;
			// 攻撃のSE
			if (sound_) {
				sound_->PlaySE(SE::Boss1BeamSpawn);
			}
			timer_ = 0;
		}
		break;
	}

	case State::BeamSpawn:
	{
		++timer_;
		float t = static_cast<float>(timer_) / kBeamSpawnFrames;
		if (t > 1.0f) { t = 1.0f; }
		const float eased = t * t * (3.0f - 2.0f * t);
		const Vector2 staffTip = StaffTip();
		for (BeamNode& node : beamNodes_) {
			node.spawnFrom = staffTip;   // 杖の先端から飛び出す(杖が動いても、先端についていく)
			node.pos = Vector2(node.spawnFrom.x + (node.target.x - node.spawnFrom.x) * eased,
				node.spawnFrom.y + (node.target.y - node.spawnFrom.y) * eased);
		}
		if (timer_ >= kBeamSpawnFrames) {
			state_ = State::BeamCharge;
			timer_ = kBeamChargeFrames;
			// 攻撃のSE
			if (sound_) {
				sound_->PlaySE(SE::Boss1BeamCharge);
			}
		}
		break;
	}

	case State::BeamCharge:
	{
		--timer_;
		const int elapsed = kBeamChargeFrames - timer_;

		// 終わり近くで、向きを固定する(ここからは避けるしかない)
		if (elapsed >= kBeamChargeFrames - kBeamLockFrames) {
			for (BeamNode& node : beamNodes_) {
				if (node.alive && !node.locked) {
					node.lockedDir = Normalized(Vector2(target_.x - node.pos.x, target_.y - node.pos.y), Vector2(0.0f, -1.0f));
					node.locked = true;
				}
			}
		}

		if (AliveNodeCount() == 0) {
			// 起点を全部壊された
			ClearBeamNodes();
			state_ = State::BeamRecover;
			timer_ = kBeamRecoverFrames;
		}
		else if (timer_ <= 0) {
			state_ = State::BeamFire;
			timer_ = kBeamFireFrames;
			// 攻撃のSE
			if (sound_) {
				sound_->PlaySE(SE::Boss1Beam);
			}
		}
		break;
	}

	case State::BeamFire:
		--timer_;
		if (timer_ <= 0 || AliveNodeCount() == 0) {
			ClearBeamNodes();
			state_ = State::BeamRecover;
			timer_ = kBeamRecoverFrames;
		}
		break;

	case State::BeamRecover:
		--timer_;
		if (timer_ <= 0) { EnterIdle(); }
		break;

		// ---- ③誘導弾 ----
	case State::HomingCharge:
		--timer_;
		if (timer_ <= 0) {
			SpawnHoming();
			state_ = State::HomingRecover;
			timer_ = kHomingRecoverFrames;
		}
		break;

	case State::HomingRecover:
		--timer_;
		if (timer_ <= 0) { EnterIdle(); }
		break;
	}

	UpdateStaff();   // 杖を、いまの状態に合わせて動かす
}

// ------------------------------------------------------------
// 状態の開始
// ------------------------------------------------------------

void EnemySpark::EnterIdle()
{
	state_ = State::Idle;
	timer_ = Random::Range(kIdleMinFrames, kIdleMaxFrames);
	waitTimer_ = 0;
	staffLocked_ = false;
	staffSpinSpeed_ = 0.0f;
}

void EnemySpark::ChooseAttack()
{
	velocity_ = Vector2(0.0f, 0.0f);   // 攻撃中は、いまの場所でワールド座標に止まる

	if (isFirstAction_) {
		isFirstAction_ = false;
		StartShot();
		return;
	}

	const int roll = Random::Range(0, 99);
	if (roll < kShotChance) {
		StartShot();
	}
	else if (roll < kShotChance + kBeamChance) {
		StartBeam();
	}
	else if (static_cast<int>(homing_.size()) < kHomingMax) {
		StartHoming();
	}
	else {
		StartShot();   // 誘導弾が多すぎるときは、単発弾
	}
}

void EnemySpark::StartShot()
{
	state_ = State::ShotCharge;
	timer_ = kShotChargeFrames;
}

void EnemySpark::StartBeam()
{
	beamOriginX_ = target_.x;   // プレイヤーの真上を目指す
	state_ = State::BeamMove;
}

void EnemySpark::StartHoming()
{
	state_ = State::HomingCharge;
	timer_ = kHomingChargeFrames;
}

void EnemySpark::FireBullet()
{
	// 杖をプレイヤーへ向けて突き出し、その先端から撃つ
	staffAngle_ = StaffAimAngle();
	staffPush_ = kStaffThrust;
	const Vector2 from = StaffTip();
	const Vector2 dir = Normalized(Vector2(target_.x - from.x, target_.y - from.y), Vector2(0.0f, -1.0f));
	// 長方形はプレイヤーの方向(進む向き)を向く
	bullets_.push_back({ from, Vector2(dir.x * kBulletSpeed, dir.y * kBulletSpeed), atan2f(dir.y, dir.x), kBulletLife });
}

void EnemySpark::SpawnHoming()
{
	// 攻撃のSE
	if (sound_) {
		sound_->PlaySE(SE::Boss1Homing);
	}
	// 杖をプレイヤーへ向けて突き出し、その先端から出す
	staffAngle_ = StaffAimAngle();
	staffPush_ = kStaffThrust;
	homing_.push_back({ StaffTip(), kHomingHp, -1 });
}

// ------------------------------------------------------------
// 移動(飛び回る)
// ------------------------------------------------------------

void EnemySpark::GetBounds(float& minX, float& maxX, float& minY, float& maxY) const
{
	const float halfW = size_.x * 0.5f;
	const float halfH = size_.y * 0.5f;

	minX = fmaxf(screenCenter_.x - screenHalfSize_.x + kScreenMargin + halfW, halfW);
	maxX = fminf(screenCenter_.x + screenHalfSize_.x - kScreenMargin - halfW, kWorldWidth - halfW);
	minY = fmaxf(screenCenter_.y - screenHalfSize_.y + kScreenMargin + halfH, kGroundY + halfH + kFloatMinHeight);
	maxY = screenCenter_.y + screenHalfSize_.y - kScreenMargin - halfH;

	if (maxX < minX) { maxX = minX; }
	if (maxY < minY) { maxY = minY; }
}

bool EnemySpark::IsInsideBounds() const
{
	float minX, maxX, minY, maxY;
	GetBounds(minX, maxX, minY, maxY);
	const Vector2 c = BodyCenter();
	return c.x >= minX - kArriveDistance && c.x <= maxX + kArriveDistance &&
		c.y >= minY - kArriveDistance && c.y <= maxY + kArriveDistance;
}

void EnemySpark::PickFlyTarget()
{
	float minX, maxX, minY, maxY;
	GetBounds(minX, maxX, minY, maxY);
	const Vector2 c = BodyCenter();

	// 画面の中のどこかへ。いまの位置から近すぎる場所は避ける
	Vector2 pick = c;
	for (int i = 0; i < 8; ++i) {
		pick = Vector2(Random::RangeF(minX, maxX), Random::RangeF(minY, maxY));
		const float dx = pick.x - c.x;
		const float dy = pick.y - c.y;
		if (dx * dx + dy * dy >= kMinHop * kMinHop) { break; }
	}
	flyTarget_ = pick;
	hasFlyTarget_ = true;
}

void EnemySpark::Fly()
{
	float minX, maxX, minY, maxY;
	GetBounds(minX, maxX, minY, maxY);
	Vector2 c = BodyCenter();

	const bool outside = c.x < minX - kArriveDistance || c.x > maxX + kArriveDistance ||
		c.y < minY - kArriveDistance || c.y > maxY + kArriveDistance;

	float maxSpeed = kFlySpeed;
	if (outside) {
		// 画面から置いていかれた: いちばん近い画面の中の点へ、ゆっくり戻る(プレイヤーより遅いので、走れば逃げ切れる)
		flyTarget_ = Vector2(Clamp(c.x, minX, maxX), Clamp(c.y, minY, maxY));
		hasFlyTarget_ = true;
		waitTimer_ = 0;
		maxSpeed = kFollowSpeed;
	}
	else if (waitTimer_ > 0) {
		--waitTimer_;   // 目標に着いたあと、少し浮かんで待つ
	}
	else {
		if (!hasFlyTarget_) { PickFlyTarget(); }
		const float dx = flyTarget_.x - c.x;
		const float dy = flyTarget_.y - c.y;
		if (dx * dx + dy * dy <= kFlyArrive * kFlyArrive) {
			hasFlyTarget_ = false;
			waitTimer_ = Random::Range(kWaitMinFrames, kWaitMaxFrames);
		}
	}

	// 目標へ向かう速度(近づくほど減速)。いまの速度から少しずつ近づけるので、ふわっと動く
	Vector2 desired(0.0f, 0.0f);
	if (hasFlyTarget_ && waitTimer_ <= 0) {
		const float dx = flyTarget_.x - c.x;
		const float dy = flyTarget_.y - c.y;
		const float dist = sqrtf(dx * dx + dy * dy);
		if (dist > 0.0001f) {
			const float speed = maxSpeed * fminf(1.0f, dist / kSlowRadius);
			desired = Vector2(dx / dist * speed, dy / dist * speed);
		}
	}
	velocity_.x += (desired.x - velocity_.x) * kSteer;
	velocity_.y += (desired.y - velocity_.y) * kSteer;
	pos_.x += velocity_.x;
	pos_.y += velocity_.y;

	// ふわふわ上下する
	bobPhase_ += kBobSpeed;
	const float bob = sinf(bobPhase_) * kBobAmp;
	pos_.y += bob - lastBob_;
	lastBob_ = bob;

	// 自分の動きで画面の外には出ない(画面の中にいたなら、画面の中に収める)
	if (!outside) {
		c = BodyCenter();
		SetCenter(Vector2(Clamp(c.x, minX, maxX), Clamp(c.y, minY, maxY)));
	}
}

bool EnemySpark::MoveToPoint(const Vector2& targetCenter, float speed)
{
	const Vector2 c = BodyCenter();
	const float dx = targetCenter.x - c.x;
	const float dy = targetCenter.y - c.y;
	const float dist = sqrtf(dx * dx + dy * dy);
	if (dist <= kArriveDistance) {
		SetCenter(targetCenter);
		return true;
	}

	// 目標に近いほどゆっくり(ただし最低速度はある)
	float step = Clamp(dist * kApproachGain, kMinApproachStep, speed);
	if (step > dist) { step = dist; }
	SetCenter(Vector2(c.x + dx / dist * step, c.y + dy / dist * step));
	return false;
}

// ------------------------------------------------------------
// 弾・誘導弾
// ------------------------------------------------------------

void EnemySpark::UpdateBullets()
{
	for (Bullet& bullet : bullets_) {
		bullet.center.x += bullet.velocity.x;
		bullet.center.y += bullet.velocity.y;
		--bullet.life;
	}

	// 時間切れ・地面・ステージの外に出たものは消す
	for (size_t i = 0; i < bullets_.size();) {
		const Bullet& b = bullets_[i];
		const float extentX = fabsf(cosf(b.angle)) * kBulletLength * 0.5f + fabsf(sinf(b.angle)) * kBulletWidth * 0.5f;
		const float extentY = fabsf(sinf(b.angle)) * kBulletLength * 0.5f + fabsf(cosf(b.angle)) * kBulletWidth * 0.5f;
		const bool dead = b.life <= 0 ||
			b.center.y - extentY <= kGroundY ||
			b.center.x < -extentX || b.center.x > kWorldWidth + extentX;
		if (dead) {
			bullets_[i] = bullets_.back();
			bullets_.pop_back();
		}
		else {
			++i;
		}
	}
}

void EnemySpark::UpdateHoming()
{
	// 誘導弾: 壊されない限り、どこまでもプレイヤーを追いかける(プレイヤーより少し遅い)
	for (Homing& h : homing_) {
		const float dx = target_.x - h.center.x;
		const float dy = target_.y - h.center.y;
		const float dist = sqrtf(dx * dx + dy * dy);
		if (dist <= kHomingSpeed) {
			h.center = target_;
		}
		else {
			h.center.x += dx / dist * kHomingSpeed;
			h.center.y += dy / dist * kHomingSpeed;
		}
	}
}

// ------------------------------------------------------------
// 当たり判定
// ------------------------------------------------------------

bool EnemySpark::HitsPlayer(const Rect& playerRect, SparkHit& hitInfo)
{
	hitInfo = SparkHit{};
	bool hit = false;

	// 単発弾(当たった弾は消える)
	for (size_t i = 0; i < bullets_.size();) {
		if (BoxHitsRect(bullets_[i].center, Vector2(kBulletLength, kBulletWidth), bullets_[i].angle, playerRect)) {
			bullets_[i] = bullets_.back();
			bullets_.pop_back();
			hit = true;
			hitInfo.shot = true;
		}
		else {
			++i;
		}
	}

	// 誘導弾(プレイヤーに触れたら、ダメージを与えて消える)
	for (size_t i = 0; i < homing_.size();) {
		if (CircleHitsRect(homing_[i].center, kHomingRadius, playerRect)) {
			homing_[i] = homing_.back();
			homing_.pop_back();
			hit = true;
			hitInfo.homing = true;
		}
		else {
			++i;
		}
	}

	return hit;
}

bool EnemySpark::HitsPlayerWithBeam(const Rect& playerRect, float& damage)
{
	if (state_ != State::BeamFire) { return false; }

	bool hit = false;
	for (const BeamNode& node : beamNodes_) {
		AttackBox box;
		if (MakeBeamBox(node, true, box) && BoxHitsRect(box.center, box.size, box.angle, playerRect)) {
			damage += kBeamDamagePerFrame;
			hit = true;
		}
	}
	return hit;
}

bool EnemySpark::HitsWeapon(const Rect& weaponRect) const
{
	// 単発弾(消さない)
	for (const Bullet& bullet : bullets_) {
		if (BoxHitsRect(bullet.center, Vector2(kBulletLength, kBulletWidth), bullet.angle, weaponRect)) { return true; }
	}

	// 誘導弾(消さない)
	for (const Homing& h : homing_) {
		if (CircleHitsRect(h.center, kHomingRadius, weaponRect)) { return true; }
	}

	// ビーム(起点)
	if (state_ == State::BeamSpawn || state_ == State::BeamCharge) {
		for (const BeamNode& node : beamNodes_) {
			if (CircleHitsRect(node.pos, kBeamNodeRadius, weaponRect)) { return true; }
		}
	}
	// ビーム(発射中)
	if (state_ == State::BeamFire) {
		for (const BeamNode& node : beamNodes_) {
			AttackBox box;
			if (MakeBeamBox(node, true, box) && BoxHitsRect(box.center, box.size, box.angle, weaponRect)) { return true; }
		}
	}

	return false;
}

int EnemySpark::BreakBeamNodes(const Rect& weaponRect)
{
	// 起点が出ている間(飛び出し・貯め・発射)は壊せる
	if (state_ != State::BeamSpawn && state_ != State::BeamCharge && state_ != State::BeamFire) { return 0; }

	int broken = 0;
	for (BeamNode& node : beamNodes_) {
		if (node.alive && CircleHitsRect(node.pos, kBeamNodeRadius, weaponRect)) {
			node.alive = false;
			++broken;
		}
	}
	return broken;
}

int EnemySpark::DamageHoming(const Rect& weaponRect, int phaseId, float damage)
{
	int hits = 0;
	for (size_t i = 0; i < homing_.size();) {
		Homing& h = homing_[i];
		if (h.lastHitPhase != phaseId && CircleHitsRect(h.center, kHomingRadius, weaponRect)) {
			h.lastHitPhase = phaseId;   // 同じ往路・復路では、もう当たらない
			h.hp -= damage;
			++hits;
			if (h.hp <= 0.0f) {
				homing_[i] = homing_.back();
				homing_.pop_back();
				continue;
			}
		}
		++i;
	}
	return hits;
}

// ------------------------------------------------------------
// 描画用の情報
// ------------------------------------------------------------

void EnemySpark::GetBullets(std::vector<AttackBox>& out) const
{
	for (const Bullet& bullet : bullets_) {
		out.push_back({ bullet.center, Vector2(kBulletLength, kBulletWidth), bullet.angle });
	}
}

void EnemySpark::GetBeams(std::vector<BeamDraw>& out) const
{
	if (state_ != State::BeamCharge && state_ != State::BeamFire) { return; }

	const bool firing = (state_ == State::BeamFire);
	const int elapsed = kBeamChargeFrames - timer_;
	if (!firing && elapsed < kBeamChargeFrames - kBeamAimFrames) { return; }   // 狙いの線は、貯める最後だけ

	for (const BeamNode& node : beamNodes_) {
		AttackBox box;
		if (!MakeBeamBox(node, firing, box)) { continue; }

		BeamStage stage = BeamStage::Fire;
		bool visible = true;
		if (!firing) {
			stage = node.locked ? BeamStage::Locked : BeamStage::Aim;
			if (node.locked) {
				const int sinceLock = elapsed - (kBeamChargeFrames - kBeamLockFrames);
				visible = ((sinceLock / kBeamBlinkInterval) % 2) == 0;   // 向きを固定した線は点滅する
			}
		}
		out.push_back({ box, stage, visible });
	}
}

void EnemySpark::GetBeamNodes(std::vector<BeamNodeDraw>& out) const
{
	const bool charging = (state_ == State::BeamCharge || state_ == State::BeamFire);
	const bool spawning = (state_ == State::BeamSpawn);
	for (const BeamNode& node : beamNodes_) {
		if (node.alive) { out.push_back({ { node.pos.x - kBeamNodeRadius, node.pos.y + kBeamNodeRadius }, kBeamNodeRadius, charging, spawning }); }
	}
}

void EnemySpark::GetHoming(std::vector<HomingDraw>& out) const
{
	for (const Homing& h : homing_) {
		out.push_back({ { h.center.x - kHomingRadius, h.center.y + kHomingRadius }, kHomingRadius, h.hp / kHomingHp });
	}
}

bool EnemySpark::IsTelegraphing() const
{
	return state_ == State::ShotCharge || state_ == State::BeamCharge || state_ == State::HomingCharge;
}

const char* EnemySpark::StateName() const
{
	switch (state_) {
	case State::Idle:          return "Idle";
	case State::ShotCharge:    return "ShotCharge";
	case State::ShotRecover:   return "ShotRecover";
	case State::BeamMove:      return "BeamMove";
	case State::BeamSpawn:     return "BeamSpawn";
	case State::BeamCharge:    return "BeamCharge";
	case State::BeamFire:      return "BeamFire";
	case State::BeamRecover:   return "BeamRecover";
	case State::HomingCharge:  return "HomingCharge";
	case State::HomingRecover: return "HomingRecover";
	}
	return "?";
}

// ------------------------------------------------------------
// 杖(Lod)
// ------------------------------------------------------------

Vector2 EnemySpark::StaffPivot() const
{
	const Vector2 body = BodyCenter();
	return { body.x + staffHand_.x, body.y + staffHand_.y };
}

Vector2 EnemySpark::StaffTip() const
{
	const Vector2 pivot = StaffPivot();
	const float length = staffPush_ + kStaffHeight * kStaffGripRatio;   // 手から先端まで(突き出しの分も含む)
	return { pivot.x + cosf(staffAngle_) * length, pivot.y + sinf(staffAngle_) * length };
}

float EnemySpark::StaffAimAngle() const
{
	const Vector2 pivot = StaffPivot();
	return atan2f(target_.y - pivot.y, target_.x - pivot.x);
}

StaffDraw EnemySpark::GetStaff() const
{
	// 画像の中心は、手から先端の向きへ「先端までの長さ - 画像の高さの半分」だけ進んだ位置
	const Vector2 pivot = StaffPivot();
	const float offset = staffPush_ + kStaffHeight * kStaffGripRatio - kStaffHeight * 0.5f;
	return {
		{ pivot.x + cosf(staffAngle_) * offset, pivot.y + sinf(staffAngle_) * offset },
		{ kStaffWidth, kStaffHeight },
		staffAngle_ };
}

void EnemySpark::UpdateStaff()
{
	// 状態ごとに「目標」を決めて、少しずつ近づける。構えのときは、本体のふわふわに合わせて杖もゆらゆら揺れる
	float targetAngle = kStaffRestAngle + sinf(bobPhase_) * kStaffSwayAmp;
	Vector2 targetHand = { kStaffHandX, kStaffHandY };
	float targetPush = 0.0f;
	float angleRate = kStaffAngleEase;
	float handRate = kStaffHandEase;

	switch (state_) {
	case State::Idle:
		break;

		// ---- ①単発弾: プレイヤーへ杖を向けて、少し引く → 撃つ瞬間に突き出す(FireBullet) → 形を保って、構えに戻る ----
	case State::ShotCharge:
		targetAngle = StaffAimAngle();
		targetPush = -kStaffPullBack;
		angleRate = 0.25f;
		break;

	case State::ShotRecover:
		if (timer_ > kShotRecoverFrames - kStaffHoldFrames) { targetAngle = staffAngle_; }
		break;

		// ---- ②ビーム: 杖を頭の上に掲げて、回す(だんだん速く) → 向きを固定する瞬間にピタッと止めて、プレイヤーへ向ける ----
	case State::BeamMove:
	case State::BeamSpawn:
		targetAngle = kPi * 0.5f;
		targetHand = { kStaffRaiseHandX, kStaffRaiseHandY };
		break;

	case State::BeamCharge:
	{
		targetHand = { kStaffRaiseHandX, kStaffRaiseHandY };
		const int elapsed = kBeamChargeFrames - timer_;
		const int lockStart = kBeamChargeFrames - kBeamLockFrames;   // ビームの向きを固定し始めるフレーム
		if (elapsed < lockStart) {
			const float t = static_cast<float>(elapsed) / static_cast<float>(lockStart);
			staffSpinSpeed_ = kStaffSpinMin + (kStaffSpinMax - kStaffSpinMin) * t * t;
			staffAngle_ = WrapAngle(staffAngle_ + staffSpinSpeed_);   // 回す(目標は使わずに、直接回す)
			targetAngle = staffAngle_;
			angleRate = 0.0f;
		}
		else {
			if (!staffLocked_) {
				staffLocked_ = true;
				staffSpinSpeed_ = 0.0f;
				staffHoldAngle_ = StaffAimAngle();   // 固定する瞬間のプレイヤーの方向
			}
			targetAngle = staffHoldAngle_;
			angleRate = kStaffLockEase;
		}
		break;
	}

	case State::BeamFire:
		targetHand = { kStaffRaiseHandX, kStaffRaiseHandY };
		targetAngle = staffLocked_ ? staffHoldAngle_ : StaffAimAngle();
		targetPush = kStaffThrust * 0.5f;   // 撃っている間は、少し前へ突き出したまま
		angleRate = kStaffLockEase;
		break;

	case State::BeamRecover:
		break;

		// ---- ③誘導弾: 杖の先で円を描く → 最後にプレイヤーへ向けて突き出す(SpawnHoming) ----
	case State::HomingCharge:
	{
		if (timer_ <= kStaffHomingAimFrames) {
			targetAngle = StaffAimAngle();
			targetPush = -kStaffPullBack * 0.5f;
			angleRate = 0.4f;
			handRate = 0.4f;
		}
		else {
			const float progress = static_cast<float>(kHomingChargeFrames - timer_) / static_cast<float>(kHomingChargeFrames);
			const float theta = progress * 2.0f * kPi * kStaffCircleLaps;
			// 杖を左右に倒しながら、手を上下に動かすと、先端が円を描く
			targetAngle = kPi * 0.5f - kStaffCircleTilt * cosf(theta);
			targetHand = { kStaffCircleHandX, kStaffCircleHandY + kStaffCircleRadius * sinf(theta) };
			angleRate = 0.35f;
			handRate = 0.35f;
		}
		break;
	}

	case State::HomingRecover:
		if (timer_ > kHomingRecoverFrames - kStaffHoldFrames) { targetAngle = staffAngle_; }
		break;
	}

	if (angleRate > 0.0f) { staffAngle_ = ApproachAngle(staffAngle_, targetAngle, angleRate); }
	staffHand_.x += (targetHand.x - staffHand_.x) * handRate;
	staffHand_.y += (targetHand.y - staffHand_.y) * handRate;
	staffPush_ += (targetPush - staffPush_) * kStaffPushEase;
}