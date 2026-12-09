#include "EnemyCentipede.h"
#include "Random.h"
#include <math.h>

namespace {
	constexpr float kPi = 3.14159265f;

	float Clamp(float value, float min, float max)
	{
		if (value < min) { return min; }
		if (value > max) { return max; }
		return value;
	}

	float Distance(const Vector2& a, const Vector2& b)
	{
		const float dx = b.x - a.x;
		const float dy = b.y - a.y;
		return sqrtf(dx * dx + dy * dy);
	}

	// from から to への向き(長さ1)
	Vector2 Direction(const Vector2& from, const Vector2& to, const Vector2& fallback)
	{
		const float len = Distance(from, to);
		if (len < 0.0001f) { return fallback; }
		return { (to.x - from.x) / len, (to.y - from.y) / len };
	}

	// 真上向きの画像を、dir の向きにするための回転角(反時計回りが正)
	float SpriteAngle(const Vector2& dir)
	{
		return atan2f(dir.y, dir.x) - kPi * 0.5f;
	}
}

EnemyCentipede::EnemyCentipede(Vector2 position, float hp, int graphHandle, int bodyCount)
	: Enemy{ position,{ kSegmentSize, kSegmentSize },{ 0.0f, 0.0f }, hp, graphHandle },
	bodyCount_{ bodyCount < 0 ? 0 : bodyCount }
{
	// 最初は、頭から右へまっすぐ体が伸びている
	const Vector2 head = HeadCenter();
	const float length = kSegmentSpacing * static_cast<float>(SegmentCount() - 1);
	trail_.push_back(head);
	trail_.push_back({ head.x + length, head.y });
	segments_.resize(static_cast<size_t>(SegmentCount()), head);
	UpdateSegments();
	EnterIdle();
	hp_ = maxHp_ = hp;
}

// ------------------------------------------------------------
// 毎フレームの更新
// ------------------------------------------------------------

void EnemyCentipede::Move(const Vector2& targetPos, float screenCenterX, float screenHalfWidth)
{
	target_ = targetPos;
	screenCenterX_ = screenCenterX;
	screenHalfWidth_ = screenHalfWidth;

	UpdateMinions();
	UpdateFastBeams();

	switch (state_) {
	case State::Idle:
		UpdateIdle();
		sound_->StopSE(SE::Boss3Dash);
		break;

		// ---- ①体当たり ----
	case State::DashCharge:
		--timer_;
		// 向きを固定するまでは、プレイヤーを追う
		if (timer_ >= kDashLockFrames) {
			aimDir_ = Direction(HeadCenter(), target_, aimDir_);
			dashRemaining_ = Distance(HeadCenter(), target_) + kDashOvershoot;
		}
		if (timer_ <= 0) {
			state_ = State::Dash;
			// 攻撃のSE
			if (sound_) {
				sound_->PlaySE(SE::Boss3Dash);
			}
		}
		break;

	case State::Dash:
		UpdateDash();
		break;

		// ---- ②回転チャージ → 広範囲ビーム ----
	case State::CircleMove:
		// 円の右端へ移動してから回り始める
		if (MoveHeadToward({ circleCenter_.x + circleRadius_, circleCenter_.y }, kCircleMoveSpeed)) {
			circleAngle_ = 0.0f;
			timer_ = 0;
			state_ = State::CircleCharge;
		}
		break;

	case State::CircleCharge:
	{
		// 攻撃のSE
		if (sound_) {
			sound_->PlaySE(SE::Boss3Charge, 0.2f, true);
		}

		++timer_;
		const float t = static_cast<float>(timer_) / static_cast<float>(kCircleChargeFrames);
		circleAngle_ += kCircleStartSpeed + (kCircleEndSpeed - kCircleStartSpeed) * t * t;   // だんだん速く
		SetHeadCenter({ circleCenter_.x + cosf(circleAngle_) * circleRadius_,
			circleCenter_.y + sinf(circleAngle_) * circleRadius_ });
		if (timer_ >= kCircleChargeFrames) {
			state_ = State::BigBeam;
			timer_ = kBigBeamFrames;
			// 攻撃のSE
			if (sound_) {
				sound_->PlaySE(SE::Boss3BigBeam, 0.4f);
			}
		}
		break;
	}

	case State::BigBeam:
		--timer_;
		circleAngle_ += kCircleEndSpeed;
		SetHeadCenter({ circleCenter_.x + cosf(circleAngle_) * circleRadius_,
			circleCenter_.y + sinf(circleAngle_) * circleRadius_ });
		if (timer_ <= 0) { EnterRecover(kCircleRecoverFrames); }
		break;

		// ---- ③ザコ敵 ----
	case State::SummonCharge:
		--timer_;
		if (timer_ <= 0) {
			SpawnMinions();
			EnterRecover(kSummonRecoverFrames);
			// 攻撃のSE
			if (sound_) {
				sound_->PlaySE(SE::Boss3Summon);
			}
		}
		break;

		// ---- ④速いビーム ----
	case State::BeamCharge:
		--timer_;
		if (timer_ >= kBeamLockFrames) {
			aimDir_ = Direction(HeadCenter(), target_, aimDir_);
		}
		if (timer_ <= 0) {
			FireFastBeam();
			EnterRecover(kBeamRecoverFrames);
		}
		break;

	case State::Recover:
		--timer_;
		if (timer_ <= 0) { EnterIdle(); }
		break;
	}

	RecordTrail();
	UpdateSegments();
}

// ------------------------------------------------------------
// 状態の開始
// ------------------------------------------------------------

void EnemyCentipede::EnterIdle()
{
	state_ = State::Idle;
	timer_ = Random::Range(kIdleMinFrames, kIdleMaxFrames);

	// いまの場所にいちばん近いところから、∞の道に戻る
	pathCenterX_ = ClampPathCenterX(screenCenterX_);
	pathT_ = NearestPathT(HeadCenter());
	isOnPath_ = false;
}

void EnemyCentipede::EnterRecover(int frames)
{
	sound_->StopSE(SE::Boss3Charge);
	state_ = State::Recover;
	timer_ = frames;
}

void EnemyCentipede::ChooseAttack()
{
	if (isFirstAction_) {
		isFirstAction_ = false;
		StartBeam();
		return;
	}

	// 直前と同じ攻撃と、いまできない攻撃は、重みを 0 にして選ぶ
	int weights[4] = { kDashWeight, kCircleWeight, kSummonWeight, kBeamWeight };
	weights[static_cast<int>(lastAttack_)] = 0;
	if (MinionCount() >= kMinionMax) { weights[static_cast<int>(Attack::Summon)] = 0; }

	int total = 0;
	for (int w : weights) { total += w; }

	int roll = Random::Range(0, total - 1);
	int index = 0;
	while (index < 3 && roll >= weights[index]) {
		roll -= weights[index];
		++index;
	}

	switch (static_cast<Attack>(index)) {
	case Attack::Dash:   StartDash();   break;
	case Attack::Circle: StartCircle(); break;
	case Attack::Summon: StartSummon(); break;
	case Attack::Beam:   StartBeam();   break;
	}
}

void EnemyCentipede::StartDash()
{
	lastAttack_ = Attack::Dash;
	state_ = State::DashCharge;
	timer_ = kDashChargeFrames;
}

void EnemyCentipede::StartCircle()
{
	lastAttack_ = Attack::Circle;
	state_ = State::CircleMove;

	// 体の長さがちょうど1周になる大きさ(上限・下限あり)
	const float length = kSegmentSpacing * static_cast<float>(SegmentCount());
	circleRadius_ = Clamp(length / (2.0f * kPi), kCircleMinRadius, kCircleMaxRadius);

	// 中心は、攻撃を始めたときのプレイヤーの真上(画面とステージの中)
	const float margin = circleRadius_ + kSegmentSize;
	float x = Clamp(target_.x, screenCenterX_ - screenHalfWidth_ + margin, screenCenterX_ + screenHalfWidth_ - margin);
	x = Clamp(x, margin, kWorldWidth - margin);
	circleCenter_ = { x, kCircleCenterY };
}

void EnemyCentipede::StartSummon()
{
	lastAttack_ = Attack::Summon;
	state_ = State::SummonCharge;
	timer_ = kSummonChargeFrames;
}

void EnemyCentipede::StartBeam()
{
	lastAttack_ = Attack::Beam;
	state_ = State::BeamCharge;
	timer_ = kBeamChargeFrames;
}

// ------------------------------------------------------------
// 移動
// ------------------------------------------------------------

Vector2 EnemyCentipede::PathPoint(float t) const
{
	return { pathCenterX_ + sinf(t) * kPathHalfWidth, kPathCenterY + sinf(2.0f * t) * kPathHalfHeight };
}

float EnemyCentipede::NearestPathT(const Vector2& p) const
{
	constexpr int kSamples = 64;
	float bestT = 0.0f;
	float bestDistance = Distance(p, PathPoint(0.0f));
	for (int i = 1; i < kSamples; ++i) {
		const float t = 2.0f * kPi * static_cast<float>(i) / static_cast<float>(kSamples);
		const float d = Distance(p, PathPoint(t));
		if (d < bestDistance) {
			bestDistance = d;
			bestT = t;
		}
	}
	return bestT;
}

float EnemyCentipede::ClampPathCenterX(float x) const
{
	const float margin = kPathHalfWidth + kSegmentSize;
	return Clamp(x, margin, kWorldWidth - margin);
}

bool EnemyCentipede::IsHeadOnScreen() const
{
	return fabsf(HeadCenter().x - screenCenterX_) <= screenHalfWidth_ - kSegmentSize;
}

void EnemyCentipede::UpdateIdle()
{
	// ∞の中心は、画面の中心へゆっくりついていく
	pathCenterX_ += Clamp(ClampPathCenterX(screenCenterX_) - pathCenterX_, -kFollowSpeed, kFollowSpeed);

	if (!isOnPath_) {
		isOnPath_ = MoveHeadToward(PathPoint(pathT_), kReturnSpeed);
		return;   // 道に戻るまでは攻撃しない
	}

	pathT_ += kPathSpeed;
	if (pathT_ >= 2.0f * kPi) { pathT_ -= 2.0f * kPi; }
	SetHeadCenter(PathPoint(pathT_));

	if (timer_ > 0) { --timer_; }
	if (timer_ <= 0 && IsHeadOnScreen()) { ChooseAttack(); }
}

bool EnemyCentipede::MoveHeadToward(const Vector2& target, float speed)
{
	const Vector2 c = HeadCenter();
	const float dist = Distance(c, target);
	if (dist <= speed) {
		SetHeadCenter(target);
		return true;
	}
	SetHeadCenter({ c.x + (target.x - c.x) / dist * speed, c.y + (target.y - c.y) / dist * speed });
	return false;
}

void EnemyCentipede::UpdateDash()
{
	const float half = kSegmentSize * 0.5f;
	Vector2 c = HeadCenter();
	c.x += aimDir_.x * kDashSpeed;
	c.y += aimDir_.y * kDashSpeed;
	dashRemaining_ -= kDashSpeed;

	// 地面に着いたら、地面に沿って横へ突進する
	if (c.y < kGroundY + half) {
		c.y = kGroundY + half;
		if (fabsf(aimDir_.x) < 0.3f) {
			dashRemaining_ = 0.0f;   // ほぼ真下に突っ込んだときは、そこで終わり
		}
		else {
			aimDir_ = { aimDir_.x > 0.0f ? 1.0f : -1.0f, 0.0f };
		}
	}

	// ステージの端で終わり
	if (c.x < half || c.x > kWorldWidth - half) {
		c.x = Clamp(c.x, half, kWorldWidth - half);
		dashRemaining_ = 0.0f;
	}

	SetHeadCenter(c);
	if (dashRemaining_ <= 0.0f) { EnterRecover(kDashRecoverFrames); }
}

void EnemyCentipede::RecordTrail()
{
	const Vector2 head = HeadCenter();
	if (Distance(head, trail_.front()) >= 1.0f) {
		trail_.push_front(head);
	}

	// 体の長さより先の、古い道は消す
	const float need = kSegmentSpacing * static_cast<float>(SegmentCount());
	float length = 0.0f;
	for (size_t i = 1; i < trail_.size(); ++i) {
		length += Distance(trail_[i - 1], trail_[i]);
		if (length >= need) {
			trail_.resize(i + 1);
			break;
		}
	}
}

void EnemyCentipede::UpdateSegments()
{
	segments_[0] = HeadCenter();

	Vector2 prev = segments_[0];
	float travelled = 0.0f;   // 頭から prev までの、道のりの長さ
	size_t next = 0;          // 次に見る道の点

	for (int i = 1; i < SegmentCount(); ++i) {
		const float want = kSegmentSpacing * static_cast<float>(i);
		Vector2 result = prev;
		while (next < trail_.size()) {
			const float seg = Distance(prev, trail_[next]);
			if (travelled + seg >= want && seg > 0.0001f) {
				const float r = (want - travelled) / seg;
				result = { prev.x + (trail_[next].x - prev.x) * r, prev.y + (trail_[next].y - prev.y) * r };
				break;
			}
			travelled += seg;
			prev = trail_[next];
			result = prev;
			++next;
		}
		segments_[static_cast<size_t>(i)] = result;
	}
}

// ------------------------------------------------------------
// ザコ敵・速いビーム
// ------------------------------------------------------------

void EnemyCentipede::SpawnMinions()
{
	// しっぽから出す
	const Vector2 tail = segments_.back();
	for (int i = 0; i < kSummonCount && MinionCount() < kMinionMax; ++i) {
		Minion m{};
		m.pos = { Clamp(tail.x - kMinionSize * 0.5f, 0.0f, kWorldWidth - kMinionSize), tail.y + kMinionSize * 0.5f };
		// 左右に分かれて飛び出す
		m.velocity = { (i % 2 == 0) ? -kMinionSpeed : kMinionSpeed, Random::RangeF(3.0f, 6.0f) };
		m.isOnGround = false;
		m.size = { kMinionSize, kMinionSize };
		m.turnTimer = Random::Range(kMinionTurnMinFrames, kMinionTurnMaxFrames);
		m.life = kMinionLifeFrames;
		minions_.push_back(m);
	}
}

void EnemyCentipede::UpdateMinions()
{
	for (Minion& m : minions_) {
		--m.life;

		m.isRight = m.velocity.x >= 0.1f ? true : false;

		// 重力
		m.velocity.y = fmaxf(m.velocity.y - kMinionGravity, -kMinionMaxFallSpeed);
		m.pos.x += m.velocity.x;
		m.pos.y += m.velocity.y;

		// 着地(足元は pos.y - kMinionSize)
		if (m.pos.y - kMinionSize <= kGroundY) {
			m.pos.y = kGroundY + kMinionSize;
			m.velocity.y = 0.0f;
			if (!m.isOnGround) {
				m.isOnGround = true;
				m.velocity.x = (target_.x < m.pos.x) ? -kMinionSpeed : kMinionSpeed;   // 最初はプレイヤーの方へ歩く
			}
		}

		// 地面では、時々向きを変えながら左右に歩く
		if (m.isOnGround && --m.turnTimer <= 0) {
			m.velocity.x = -m.velocity.x;
			m.turnTimer = Random::Range(kMinionTurnMinFrames, kMinionTurnMaxFrames);
		}

		// ステージの端で折り返す
		if (m.pos.x < 0.0f) {
			m.pos.x = 0.0f;
			m.velocity.x = kMinionSpeed;
		}
		else if (m.pos.x + kMinionSize > kWorldWidth) {
			m.pos.x = kWorldWidth - kMinionSize;
			m.velocity.x = -kMinionSpeed;
		}
	}

	for (size_t i = 0; i < minions_.size();) {
		if (minions_[i].life <= 0) {
			minions_[i] = minions_.back();
			minions_.pop_back();
		}
		else {
			++i;
		}
	}
}

void EnemyCentipede::FireFastBeam()
{
	// 攻撃のSE
	if (sound_) {
		sound_->PlaySE(SE::BossBeam);
	}
	const Vector2 head = HeadCenter();
	// ビームの後ろの端が、頭の中心から出る
	const Vector2 center = { head.x + aimDir_.x * kFastBeamLength * 0.5f, head.y + aimDir_.y * kFastBeamLength * 0.5f };
	fastBeams_.push_back({ center,{ aimDir_.x * kFastBeamSpeed, aimDir_.y * kFastBeamSpeed },
		atan2f(aimDir_.y, aimDir_.x), kFastBeamLife });
}

void EnemyCentipede::UpdateFastBeams()
{
	for (size_t i = 0; i < fastBeams_.size();) {
		FastBeam& b = fastBeams_[i];
		b.center.x += b.velocity.x;
		b.center.y += b.velocity.y;
		--b.life;

		// 時間切れ・全体が地面の下やステージの外に出たら消す
		const bool dead = b.life <= 0 ||
			b.center.y < kGroundY - kFastBeamLength * 0.5f ||
			b.center.x < -kFastBeamLength || b.center.x > kWorldWidth + kFastBeamLength;
		if (dead) {
			fastBeams_[i] = fastBeams_.back();
			fastBeams_.pop_back();
		}
		else {
			++i;
		}
	}
}

// ------------------------------------------------------------
// 節の向き
// ------------------------------------------------------------

float EnemyCentipede::SegmentAngle(int segment) const
{
	const Vector2 up = { 0.0f, 1.0f };

	if (segment == 0) {
		// 頭: 少し前に通った位置から、いまの位置への向き(進んでいる向き)
		constexpr float kLookBack = 12.0f;
		const Vector2 head = segments_[0];
		Vector2 back = trail_.back();
		for (const Vector2& p : trail_) {
			if (Distance(head, p) >= kLookBack) {
				back = p;
				break;
			}
		}
		return SpriteAngle(Direction(back, head, up));
	}

	// 体・しっぽ: 後ろの節から、前の節への向き(しっぽは自分から前の節へ)
	const size_t i = static_cast<size_t>(segment);
	const Vector2 front = segments_[i - 1];
	const Vector2 back = (segment == SegmentCount() - 1) ? segments_[i] : segments_[i + 1];
	return SpriteAngle(Direction(back, front, up));
}

// ------------------------------------------------------------
// 当たり判定
// ------------------------------------------------------------

Rect EnemyCentipede::SegmentRect(int segment) const
{
	const Vector2 c = segments_[static_cast<size_t>(segment)];
	const float half = kSegmentSize * 0.5f;
	return { c.x - half, c.x + half, c.y + half, c.y - half };
}

Rect EnemyCentipede::BigBeamRect() const
{
	// 円の中心から地面まで
	return { circleCenter_.x - kBigBeamWidth * 0.5f, circleCenter_.x + kBigBeamWidth * 0.5f, circleCenter_.y, kGroundY };
}

bool EnemyCentipede::HitsPlayer(const Rect& playerRect)
{
	bool hit = false;

	// 速いビーム(当たったら消える)
	for (size_t i = 0; i < fastBeams_.size();) {
		if (BoxHitsRect(fastBeams_[i].center, { kFastBeamLength, kFastBeamWidth }, fastBeams_[i].angle, playerRect)) {
			fastBeams_[i] = fastBeams_.back();
			fastBeams_.pop_back();
			hit = true;
		}
		else {
			++i;
		}
	}

	return hit;
}

CentipedeTouch EnemyCentipede::TouchesPlayer(const Rect& playerRect) const
{
	bool body = false;
	for (int i = 0; i < SegmentCount(); ++i) {
		if (IsHit(playerRect, SegmentRect(i))) { body = true; break; }
	}
	if (body && state_ == State::Dash) { return CentipedeTouch::Dash; }   // 体当たり中の体

	for (const Minion& m : minions_) {
		if (IsHit(playerRect, MakeRect(m.pos, { kMinionSize, kMinionSize }))) { return CentipedeTouch::Minion; }
	}
	return body ? CentipedeTouch::Body : CentipedeTouch::None;
}

bool EnemyCentipede::HitsPlayerWithBigBeam(const Rect& playerRect, float& damage) const
{
	if (state_ != State::BigBeam || !IsHit(playerRect, BigBeamRect())) { return false; }
	damage += kBigBeamDamagePerFrame;
	return true;
}

bool EnemyCentipede::HitsWeapon(const Rect& weaponRect) const
{
	// 速いビーム(消さない)
	for (const FastBeam& beam : fastBeams_) {
		if (BoxHitsRect(beam.center, Vector2(kFastBeamLength, kFastBeamWidth), beam.angle, weaponRect)) { return true; }
	}

	// 広範囲ビームチャージ中
	if (state_ == State::CircleCharge) {
		for (int i = 0; i < SegmentCount(); ++i) {
			if (IsHit(weaponRect, SegmentRect(i))) { return true; }
		}
	}

	// 広範囲ビーム
	if (state_ == State::BigBeam && IsHit(weaponRect, BigBeamRect())) { return true; }

	// 体当たり(突進中の体)
	if (state_ == State::Dash) {
		for (int i = 0; i < SegmentCount(); ++i) {
			if (IsHit(weaponRect, SegmentRect(i))) { return true; }
		}
	}

	return false;
}

bool EnemyCentipede::FindBodyHit(const Rect& weaponRect, Vector2& hitCenter, float& damageRate) const
{
	bool found = false;
	for (int i = 0; i < SegmentCount(); ++i) {
		if (!IsHit(weaponRect, SegmentRect(i))) { continue; }
		const float rate = (i == 0) ? kHeadDamageRate
			: (i == SegmentCount() - 1) ? kTailDamageRate : kBodyDamageRate;
		// 複数の節に重なっているときは、倍率がいちばん高い節
		if (rate > 0.0f && (!found || rate > damageRate)) {
			found = true;
			damageRate = rate;
			hitCenter = segments_[static_cast<size_t>(i)];
		}
	}
	return found;
}

int EnemyCentipede::DefeatMinions(const Rect& weaponRect)
{
	int defeated = 0;
	for (size_t i = 0; i < minions_.size();) {
		if (IsHit(weaponRect, MakeRect(minions_[i].pos, { kMinionSize, kMinionSize }))) {
			minions_[i] = minions_.back();
			minions_.pop_back();
			++defeated;
		}
		else {
			++i;
		}
	}
	return defeated;
}

// ------------------------------------------------------------
// 描画用の情報
// ------------------------------------------------------------

void EnemyCentipede::GetSegments(std::vector<CentipedeSegmentDraw>& out) const
{
	for (int i = SegmentCount() - 1; i >= 0; --i) {
		const CentipedePartType type = (i == 0) ? CentipedePartType::Head
			: (i == SegmentCount() - 1) ? CentipedePartType::Tail : CentipedePartType::Body;
		out.push_back({ segments_[static_cast<size_t>(i)], SegmentAngle(i), type });
	}
}

void EnemyCentipede::GetMinions(std::vector<Minion>& out) const
{
	for (const Minion& m : minions_) {
		out.push_back(m);
	}
}

void EnemyCentipede::GetFastBeams(std::vector<AttackBox>& out) const
{
	for (const FastBeam& b : fastBeams_) {
		out.push_back({ b.center,{ kFastBeamLength, kFastBeamWidth }, b.angle });
	}
}

bool EnemyCentipede::GetAimLine(CentipedeAimDraw& out) const
{
	if (state_ != State::DashCharge && state_ != State::BeamCharge) { return false; }

	const int lockFrames = (state_ == State::DashCharge) ? kDashLockFrames : kBeamLockFrames;
	const Vector2 head = HeadCenter();
	out.box.center = { head.x + aimDir_.x * kAimLineLength * 0.5f, head.y + aimDir_.y * kAimLineLength * 0.5f };
	out.box.size = { kAimLineLength, kAimLineWidth };
	out.box.angle = atan2f(aimDir_.y, aimDir_.x);
	out.isLocked = timer_ < lockFrames;
	out.isVisible = !out.isLocked || ((timer_ / 3) % 2) == 0;
	return true;
}

bool EnemyCentipede::GetBigBeam(CentipedeBigBeamDraw& out) const
{
	const bool firing = (state_ == State::BigBeam);
	const bool warning = (state_ == State::CircleCharge && timer_ >= kCircleChargeFrames - kBigBeamWarnFrames);
	if (!firing && !warning) { return false; }

	out.rect = BigBeamRect();
	out.isFiring = firing;
	out.isVisible = firing || ((timer_ / kBlinkInterval) % 2) == 0;
	return true;
}

bool EnemyCentipede::IsElectrified() const
{
	return state_ == State::Dash;
}

float EnemyCentipede::ChargeRatio() const
{
	if (state_ != State::CircleCharge) { return 0.0f; }
	return static_cast<float>(timer_) / static_cast<float>(kCircleChargeFrames);
}

bool EnemyCentipede::IsTelegraphing() const
{
	return state_ == State::DashCharge || state_ == State::SummonCharge || state_ == State::BeamCharge;
}

const char* EnemyCentipede::StateName() const
{
	switch (state_) {
	case State::Idle:         return "Idle";
	case State::DashCharge:   return "DashCharge";
	case State::Dash:         return "Dash";
	case State::CircleMove:   return "CircleMove";
	case State::CircleCharge: return "CircleCharge";
	case State::BigBeam:      return "BigBeam";
	case State::SummonCharge: return "SummonCharge";
	case State::BeamCharge:   return "BeamCharge";
	case State::Recover:      return "Recover";
	}
	return "?";
}