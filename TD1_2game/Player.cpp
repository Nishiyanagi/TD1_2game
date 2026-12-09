#include "Player.h"
#include "Line.h"
#include "Vector2.h"
#include "Camera.h"
#include "Pad.h"
#include "InputDevice.h"
#include "World.h"
#include <math.h>
#include <Novice.h>

Player::Player(Vector2 position, Vector2 speed, Vector2 range, float hp, Camera* camera, int graphHandle)
	:pos_{ position },
	velocity_{ speed },
	size_{ range },
	acceleration_{ 0.0f,0.5f },
	hp_{ hp },
	maxHp_{ hp },
	camera_{ camera },
	graphHandle_{ graphHandle } {
}

//bool Player::Defence() {
//	if (InputDevice::IsPressMouse(1) || InputDevice::IsPressButton(kPadButton11)) {
//		return isDefence_ = true;
//
//
//	}
//	else {
//		return isDefence_ = false;
//	}
//}

bool Player::PressMove() {
	if (Novice::CheckHitKey(DIK_A) || Novice::CheckHitKey(DIK_D)) {
		return true;
	}
	else {
		return false;
	}
}

void Player::Jump(const char* keys, const char* preKeys, Vector2& speed) {

	// ジャンプの入力: 上向きの初速を与えるだけ。動かすのは UpdateGravity
	if (keys[DIK_SPACE] && !preKeys[DIK_SPACE] || InputDevice::IsTriggerButton(kPadButton10)) {
		jumpCount_++;
		speed.y = 10.0f * (1.0f - jumpCount_ / 20);

		isJump_ = true;
	}
}

bool Player::isJump()
{
	return isJump_;
}

void Player::UpdateGravity() {
	// 縦の移動(ジャンプの初速も、落下も、ここで動かす)
	pos_.y += velocity_.y;

	// 重力は常に一定でかかる
	velocity_.y -= acceleration_.y;

	// 落ちる速さの上限
	if (velocity_.y < -kMaxFallSpeed) {
		velocity_.y = -kMaxFallSpeed;
	}

	// 地面に着いた(足元は pos_.y - size_.y)
	const float groundY = fmaxf(line->StartPos().y, line->EndPos().y) + size_.y;
	if (pos_.y <= groundY) {
		pos_.y = groundY;
		velocity_.y = 0.0f;
		jumpCount_ = 0;
		isJump_ = false;
	}
}

void Player::Move(const char* keys, const char* preKeys, Vector2 speed, Pads* pad) {
	if (isPressDash_ && dashDuration_ <= 0 && !isDashCoolTime_)
	{
		dashTimer_++;
		if (dashTimer_ >= 15)
		{
			dashTimer_ = 0;
			isPressDash_ = false;
		}
		else
		{
			if (isRight_)
			{
				if (keys[DIK_D] && !preKeys[DIK_D] || static_cast<float>(*pad->Lx()) > 0 && !(preLx_ > 0)) {//二回Dキーを押した時
					isPressDash_ = false;
					isDash_ = true;
				}
			}
			else
			{
				if (keys[DIK_A] && !preKeys[DIK_A] || static_cast<float>(*pad->Lx()) < -1 && !(preLx_ < 0)) {//二回Aキーを押した時
					isPressDash_ = false;
					isDash_ = true;
				}
			}
		}
	}
	if (isDash_)//ダッシュ中
	{
		if (isRight_)
		{
			dashDuration_++;
			if (dashDuration_ <= dashCoolTimerMax_ / 2)
			{
				pos_.x += (speed.x - dashDuration_ / 15) * 3;
				if (dashDuration_ >= 24 && (keys[DIK_A] || keys[DIK_D] || *pad->Lx() > 1 || *pad->Lx() < -1))
				{
					dashDuration_ = 0;
					isDash_ = false;
					isDashCoolTime_ = true;
				}
			}
			else
			{
				dashDuration_ = 0;
				isDash_ = false;
				isDashCoolTime_ = true;
			}
		}
		else
		{
			dashDuration_++;
			if (dashDuration_ <= dashCoolTimerMax_ / 2)
			{
				pos_.x -= (speed.x - dashDuration_ / 15) * 3;
				if (dashDuration_ >= 24 && (keys[DIK_A] || keys[DIK_D] || *pad->Lx() > 1 || *pad->Lx() < -1))
				{
					dashDuration_ = 0;
					isDash_ = false;
					isDashCoolTime_ = true;
				}
			}
			else
			{
				dashDuration_ = 0;
				isDash_ = false;
				isDashCoolTime_ = true;
			}
		}
	}
	if (isDashCoolTime_)
	{
		dashCoolTimer_++;
		if (dashCoolTimer_ >= dashCoolTimerMax_)
		{
			dashCoolTimer_ = 0;
			isDashCoolTime_ = false;
		}
	}
	if (keys[DIK_D] && dashDuration_ <= 0) {
		pos_.x += speed.x;
		isRight_ = true;
		if (!preKeys[DIK_D])
		{
			isPressDash_ = true;
		}
	}
	if (keys[DIK_A] && dashDuration_ <= 0) {
		pos_.x -= speed.x;
		isRight_ = false;
		if (!preKeys[DIK_A])
		{
			isPressDash_ = true;
		}
	}
	if (*pad->Lx() > 0 && dashDuration_ <= 0) {
		if (!(preLx_ > 0))
		{
			isRight_ = true;
			isPressDash_ = true;
		}
	}
	if (*pad->Lx() < 0 && dashDuration_ <= 0) {
		if (!(preLx_ < 0))
		{
			isRight_ = false;
			isPressDash_ = true;
		}
	}

	preLx_ = *pad->Lx();
	InputDevice::GetAnalogInputLeft(pad->Lx(), pad->Ly());//Lスティックが入力された時の値を返す関数
	speed.x *= static_cast<float>(*pad->Lx()) / 32768;
	pos_.x += speed.x;
}

void Player::ClampX(float minX, float maxX)
{
	if (pos_.x < minX) { pos_.x = minX; }
	if (pos_.x + size_.x > maxX) { pos_.x = maxX - size_.x; }

}

void Player::Show()
{
	Novice::ScreenPrintf(0, 40, "SingleAttack:%d", isSingleAttack_ ? 1 : 0);
}

bool Player::WeaponHit() {

	return false;
}

void Player::Heal(float amount)
{
	if (amount <= 0.0f || hp_ <= 0.0f) { return; }   // HP0(やられた後)は回復しない
	hp_ += amount;
	if (hp_ > maxHp_) { hp_ = maxHp_; }
}

void Player::CalcAimDirection(Vector2& mouseDirection) const {

	int lx = 0;
	int ly = 0;
	constexpr float kStickMax = 32768.0f;
	constexpr float kDeadZone = 0.3f;     // これより小さい入力は「倒していない」とみなす
	constexpr float kAimLength = 300.0f; // 方向ベクトルの長さ(マウス操作での、プレイヤーからカーソルまでの距離に相当)


	// パッド操作中はマウスを使わず、左スティックの向きで狙う(倒していなければ向いている方向)
	if (InputDevice::UsePad()) {

		InputDevice::GetAnalogInputLeft(&lx, &ly);


		float x = static_cast<float>(lx) / kStickMax;
		float y = static_cast<float>(ly) / -kStickMax;   // スティックは上が負なので、ワールド(Y上向き)に合わせて反転
		const float length = sqrtf(x * x + y * y);

		if (length < kDeadZone) {
			x = isRight_ ? 1.0f : -1.0f;
			y = 0.0f;
		}
		else {
			x /= length;
			y /= length;
		}

		mouseDirection = { x * kAimLength, y * kAimLength };
		return;
	}

	int mousePositionX{};
	int mousePositionY{};
	InputDevice::GetMousePosition(&mousePositionX, &mousePositionY);//マウスのポジション取得(スクリーン座標)

	// マウスをワールド座標(Y上向き)に変換して、プレイヤーの中心からの向きを求める
	// (カメラがスクロールしていてもずれない)
	const Vector2 mouseWorld = camera_->ScreenToWorld(
		Vector2(static_cast<float>(mousePositionX), static_cast<float>(mousePositionY)));
	const Vector2 playerCenter = { pos_.x + size_.x * 0.5f, pos_.y - size_.y * 0.5f };

	mouseDirection.x = mouseWorld.x - playerCenter.x;
	mouseDirection.y = mouseWorld.y - playerCenter.y;
}

void Player::GetCursorDirection(Vector2& mouseDirection) {

	CalcAimDirection(mouseDirection);

	//Novice::ScreenPrintf(200, 0, "mouseDirection.x:%.1f", mouseDirection.x);
	//Novice::ScreenPrintf(200, 20, "mouseDirection.y:%.1f", mouseDirection.y);
}

void Player::UpdateAttack(Vector2& mouseDirection) {
	const bool pressed = InputDevice::IsPressMouse(0) || InputDevice::IsPressButton(kPadButton15) || InputDevice::IsPressButton(kPadButton9);

	// 押した瞬間だけ投げる(押しっぱなしにしても連続では出ない。戻ってくるまでは次を投げられない)
	if (pressed && !prevAttackPressed_ && !isSingleAttack_) {
		GetCursorDirection(mouseDirection);
		isSingleAttack_ = true;
	}
	prevAttackPressed_ = pressed;
}

void Player::Damage(float amount)
{
	if (amount <= 0.0f) { return; }
	hp_ -= amount;
	if (hp_ < 0.0f) { hp_ = 0.0f; }
}

bool Player::isAttack() {
	if (isSingleAttack_)
	{
		attackFrame_++;
		if (attackFrame_ <= 30)
		{
			return true;
		}
		else if (attackFrame_ >= 60)
		{
			attackFrame_ = 60;
			return false;
		}
	}
	else
	{
		attackFrame_ = 0;
	}
	return false;
}

bool Player::isDash()
{
	return isDash_;
}

Vector2 Player::Pos() {//場所確認
	return pos_;
}
Vector2 Player::Size() {//大きさ確認
	return size_;
}
//ども
Vector2* Player::Velocity() {//速度確認
	return &velocity_;
}
float  Player::JumpCount() {//ジャンプ回数確認
	return jumpCount_;
}
float  Player::HP() {//HP確認
	return hp_;
}
float  Player::HPMax() {//HP確認
	return maxHp_;
}

float Player::DashCoolTimer()
{
	return dashCoolTimer_;
}

float Player::DashCoolTimerMax()
{
	return dashCoolTimerMax_;
}

int Player::AttackFrame()
{
	return attackFrame_;
}

int Player::GameOverFrame()
{
	gameOverFrame_ += 0.5f;
	if (gameOverFrame_ >= 59)
	{
		gameOverFrame_ = 59;
	}
	return static_cast<int>(gameOverFrame_);
}

bool Player::isRight() {
	return isRight_;
}

bool Player::isSingleAttack() {
	return isSingleAttack_;
}
bool Player::SetSingleAttack(bool isSingleAttack) {

	return isSingleAttack_ = isSingleAttack;
}
