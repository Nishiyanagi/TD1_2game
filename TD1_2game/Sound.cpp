#include "Sound.h"

void Sound::Load()
{

	// ====SoundsEffects====
	// UI
	seHandles_[static_cast<size_t>(SE::CursorMovement)]		= Novice::LoadAudio("./Resources/Sounds/SE/UI/CursorMovement.mp3");
	seHandles_[static_cast<size_t>(SE::Decision)]			= Novice::LoadAudio("./Resources/Sounds/SE/UI/decision.mp3");
	seHandles_[static_cast<size_t>(SE::Cancel)]				= Novice::LoadAudio("./Resources/Sounds/SE/UI/cancel.mp3");

	// ====BGMHandle====
	// Boss
	bgmHandles_[static_cast<size_t>(BGM::Boss1)]		= Novice::LoadAudio("./Resources/Sounds/BGM/Boss/boss1BGM.mp3");
	bgmHandles_[static_cast<size_t>(BGM::Boss2)]		= Novice::LoadAudio("./Resources/Sounds/BGM/Boss/boss2BGM.mp3");
	bgmHandles_[static_cast<size_t>(BGM::Boss3)]		= Novice::LoadAudio("./Resources/Sounds/BGM/Boss/boss3BGM.mp3");

	
}

void Sound::PlaySE(SE se, float volume)
{
	size_t index = static_cast<size_t>(se);
	if (index < seHandles_.size()) {
		// 第2引数は false（ループしない）
		Novice::PlayAudio(seHandles_[index], false, volume);
	}
}

//void Sound::PlaySE(ComplexSE se, float volume) {
//	switch (se) {
//	case ComplexSE::PortalAppearing:
//		PlaySE(SE::PortalAppearing1, volume);
//		PlaySE(SE::PortalAppearing2, volume);
//		break;
//	}
//}

void Sound::PlayBGM(BGM bgm, float volume) {
	// すでに同じBGMが再生中なら何もしない（毎フレーム呼んでも最初から再生し直されない）
	if (currentBGM_ == bgm && Novice::IsPlayingAudio(currentBGMVoiceHandle_)) {
		return;
	}

	// 別のBGMが流れていたら先に止める
	StopBGM();

	size_t index = static_cast<size_t>(bgm);
	if (index < bgmHandles_.size()) {
		// 第2引数を true にしてループ再生し、再生ハンドルを保存する
		currentBGMVoiceHandle_ = Novice::PlayAudio(bgmHandles_[index], true, volume);
		currentBGM_ = bgm;
	}
}

void Sound::StopBGM() {
	if (currentBGMVoiceHandle_ != -1) {
		Novice::StopAudio(currentBGMVoiceHandle_);
		currentBGMVoiceHandle_ = -1;
	}
	currentBGM_ = BGM::None;
}

void Sound::PauseBGM() {
	if (currentBGMVoiceHandle_ != -1 && Novice::IsPlayingAudio(currentBGMVoiceHandle_)) {
		Novice::PauseAudio(currentBGMVoiceHandle_);
	}
}

void Sound::ResumeBGM() {
	if (currentBGMVoiceHandle_ != -1 && !Novice::IsPlayingAudio(currentBGMVoiceHandle_)) {
		Novice::ResumeAudio(currentBGMVoiceHandle_);
	}
}

void Sound::SetBGMVolume(float volume) {
	if (currentBGMVoiceHandle_ != -1) {
		Novice::SetAudioVolume(currentBGMVoiceHandle_, volume);
	}
}