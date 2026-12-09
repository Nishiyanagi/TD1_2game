#include "TitleMenu.h"
#include "Sound.h"
#include <Novice.h>

void TitleMenu::Init(int graphHandle, int frameWidth, int frameHeight, Sound* sound)
{
	graphHandle_ = graphHandle;
	frameWidth_ = frameWidth;
	frameHeight_ = frameHeight;
	sound_ = sound;
	Reset();
}

void TitleMenu::Reset()
{
	cursor_ = 0;
	lockFrames_ = kInputLockFrames;
}

TitleMenu::Action TitleMenu::Update(int moveY, bool confirm)
{
	// 出た直後は、入力を受け付けない
	if (lockFrames_ > 0) {
		--lockFrames_;
		return Action::None;
	}

	// 上下で選ぶ(端でループ)
	if (moveY != 0) {
		const int step = (moveY > 0) ? 1 : -1;
		cursor_ = (cursor_ + step + kItemCount) % kItemCount;
		if (sound_) { sound_->PlaySE(SE::CursorMovement); }
	}

	// 決定
	if (confirm) {
		if (sound_) { sound_->PlaySE(SE::Decision); }
		switch (cursor_) {
		case 0: return Action::PlayGame;
		case 1: return Action::SETTING;
		case 2: return Action::Exit;
		}
	}
	return Action::None;
}

void TitleMenu::Draw(int x, int y, int alpha) const
{
	if (alpha <= 0) { return; }
	if (alpha > 255) { alpha = 255; }
	const unsigned int color = 0xFFFFFF00u | static_cast<unsigned int>(alpha);

	// カーソルの位置と同じ番号の1枚を切り出して描く
	Novice::DrawQuad(
		x, y,
		x + frameWidth_, y,
		x, y + frameHeight_,
		x + frameWidth_, y + frameHeight_,
		cursor_ * frameWidth_, 0, frameWidth_, frameHeight_,
		graphHandle_, color);
}