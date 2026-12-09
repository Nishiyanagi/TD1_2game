#include "Sound.h"

void Sound::Load()
{

	// ====SoundsEffects====
	// UI
	seHandles_[static_cast<size_t>(SE::CursorMovement)] = Novice::LoadAudio("./Resources/Sounds/SE/UI/cursorMovement.mp3");
	seHandles_[static_cast<size_t>(SE::Decision)] = Novice::LoadAudio("./Resources/Sounds/SE/UI/decision.mp3");
	seHandles_[static_cast<size_t>(SE::Cancel)] = Novice::LoadAudio("./Resources/Sounds/SE/UI/cancel.mp3");
	// Player
	seHandles_[static_cast<size_t>(SE::PlayerDamage)] = Novice::LoadAudio("./Resources/Sounds/SE/Player/playerDamage.mp3");
	seHandles_[static_cast<size_t>(SE::Boomerang)] = Novice::LoadAudio("./Resources/Sounds/SE/Player/boomerang.mp3");
	seHandles_[static_cast<size_t>(SE::WeaponElectric)] = Novice::LoadAudio("./Resources/Sounds/SE/Player/weaponElectric.mp3");
	seHandles_[static_cast<size_t>(SE::WeaponCharge)] = Novice::LoadAudio("./Resources/Sounds/SE/Player/weaponCharge.mp3");
	seHandles_[static_cast<size_t>(SE::Jump)] = Novice::LoadAudio("./Resources/Sounds/SE/Player/jump.mp3");
	seHandles_[static_cast<size_t>(SE::LandingJump)] = Novice::LoadAudio("./Resources/Sounds/SE/Player/landingJump.mp3");
	seHandles_[static_cast<size_t>(SE::Eat)] = Novice::LoadAudio("./Resources/Sounds/SE/Player/eat.mp3");
	// Enemy
	seHandles_[static_cast<size_t>(SE::EnemyDamage)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/enemyDamage.mp3");
	seHandles_[static_cast<size_t>(SE::BossBeam)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/bossBeam.mp3");
	seHandles_[static_cast<size_t>(SE::Boss1Beam)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss1Beam.mp3");
	seHandles_[static_cast<size_t>(SE::Boss1BeamSpawn)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss1BeamSpawn.mp3");
	seHandles_[static_cast<size_t>(SE::Boss1BeamCharge)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss1BeamCharge.mp3");
	seHandles_[static_cast<size_t>(SE::Boss1Homing)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss1Homing.mp3");
	seHandles_[static_cast<size_t>(SE::Boss2OrbitAttack)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss2OrbitAttack.mp3");
	seHandles_[static_cast<size_t>(SE::Boss2Split)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss2Split.mp3");
	seHandles_[static_cast<size_t>(SE::Boss2Thunder)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss2Thunder.mp3");
	seHandles_[static_cast<size_t>(SE::Boss3Dash)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss3Dash.mp3");
	seHandles_[static_cast<size_t>(SE::Boss3Charge)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss3Charge.mp3");
	seHandles_[static_cast<size_t>(SE::Boss3BigBeam)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss3BigBeam.mp3");
	seHandles_[static_cast<size_t>(SE::Boss3Summon)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/boss3Summon.mp3");
	seHandles_[static_cast<size_t>(SE::HealingItem)] = Novice::LoadAudio("./Resources/Sounds/SE/Enemy/healingItem.mp3");
	// Scene(音を用意したら、コメントを外す。Sound.h の SE にも名前を足す)
	seHandles_[static_cast<size_t>(SE::StageClear)]		= Novice::LoadAudio("./Resources/Sounds/SE/Scene/Clear/stageClear.mp3");
	seHandles_[static_cast<size_t>(SE::GameOver)]			= Novice::LoadAudio("./Resources/Sounds/SE/Scene/GameOver/gameOver1.mp3");
	// Title(音を用意したら、コメントを外す。Sound.h の SE にも名前を足す)
	//seHandles_[static_cast<size_t>(SE::TitleCharge)]		= Novice::LoadAudio("./Resources/Sounds/SE/Title/titleCharge.mp3");
	//seHandles_[static_cast<size_t>(SE::TitleLogoLight)]		= Novice::LoadAudio("./Resources/Sounds/SE/Title/titleLogoLight.mp3");
	//seHandles_[static_cast<size_t>(SE::TitleThunder)]		= Novice::LoadAudio("./Resources/Sounds/SE/Title/titleThunder.mp3");


	// ====BGMHandle====
	// Boss
	bgmHandles_[static_cast<size_t>(BGM::Boss1)]	= Novice::LoadAudio("./Resources/Sounds/BGM/Boss/boss1BGM.mp3");
	bgmHandles_[static_cast<size_t>(BGM::Boss2)]	= Novice::LoadAudio("./Resources/Sounds/BGM/Boss/boss2BGM.mp3");
	bgmHandles_[static_cast<size_t>(BGM::Boss3)]	= Novice::LoadAudio("./Resources/Sounds/BGM/Boss/boss3BGM.mp3");	
	bgmHandles_[static_cast<size_t>(BGM::Title)]	= Novice::LoadAudio("./Resources/Sounds/BGM/Title/titleBGM1.mp3");
	/*bgmHandles_[static_cast<size_t>(BGM::Clear)]	= Novice::LoadAudio("./Resources/Sounds/BGM/GameOver/gameOverBGM1.mp3");
	bgmHandles_[static_cast<size_t>(BGM::GameOver)] = Novice::LoadAudio("./Resources/Sounds/BGM/Title/titleBGM1.mp3");*/


}

void Sound::PlaySE(SE se, float volume, bool isLoop) {
	size_t index = static_cast<size_t>(se);
	if (index < seHandles_.size()) {
		// ループSEの場合、すでに鳴っていたら二重再生を防ぐ
		if (isLoop && seVoiceHandles_[index] != -1 && Novice::IsPlayingAudio(seVoiceHandles_[index])) {
			return;
		}
		// 再生して返ってきた「再生ハンドル」を保存しておく
		seVoiceHandles_[index] = Novice::PlayAudio(seHandles_[index], isLoop, volume);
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

void Sound::StopSE(SE se) {
	size_t index = static_cast<size_t>(se);
	if (index < seVoiceHandles_.size()) {
		if (seVoiceHandles_[index] != -1) {
			Novice::StopAudio(seVoiceHandles_[index]);
			seVoiceHandles_[index] = -1;
		}
	}
}

//void Sound::StopSE(ComplexSE se) {
//	switch (se) {
//	case ComplexSE::PortalAppearing:
//		StopSE(SE::PortalAppearing1);
//		StopSE(SE::PortalAppearing2);
//		break;
//	}
//}

void Sound::StopAllSE() {
	for (size_t i = 0; i < seVoiceHandles_.size(); ++i) {
		if (seVoiceHandles_[i] != -1) {
			Novice::StopAudio(seVoiceHandles_[i]);
			seVoiceHandles_[i] = -1;
		}
	}
}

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