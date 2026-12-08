#include "PauseScenes.h"
#include "Sound.h"
#include <Novice.h>

void PauseScenes::Init(int graphHandle, Sound* sound)
{
	graphHandle_ = graphHandle;
	sound_ = sound;
	Reset();
}

void PauseScenes::Reset()
{
	cursor_ = 0;
	lockFrames_ = kInputLockFrames;
}

PauseScenes::Action PauseScenes::Update(int moveY, bool confirm)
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
		case 0: return Action::CONTINUE;
		case 1: return Action::SETTING;
		case 2: return Action::StageSelect;
		case 3: return Action::Title;
		case 4: return Action::Exit;
		}
	}
	return Action::None;
}

void PauseScenes::Draw(int x, int y, int alpha) const
{
	if (alpha <= 0) { return; }
	if (alpha > 255) { alpha = 255; }
	const unsigned int color = 0xFFFFFF00u | static_cast<unsigned int>(alpha);

	// カーソルの位置と同じ番号の1枚を切り出して描く
	Novice::DrawQuad(
		x, y,
		x + kFrameWidth, y,
		x, y + kFrameHeight,
		x + kFrameWidth, y + kFrameHeight,
		cursor_ * kFrameWidth, 0, kFrameWidth, kFrameHeight,
		graphHandle_, color);
}