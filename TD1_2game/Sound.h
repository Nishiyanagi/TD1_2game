#pragma once
#include<Novice.h>
#include <array>

// SEの種類の定義
enum class SE {
	// UI
	CursorMovement,
	Decision,
	Cancel,
	// Player
	PlayerDamage,
	Boomerang,
	WeaponElectric,
	WeaponCharge,
	Jump,
	Eat,
	LandingJump,
	// Enemy
	EnemyDamage,
	BossBeam,
	Boss1BeamSpawn,
	Boss1Beam,
	Boss1BeamCharge,
	Boss1Homing,
	Boss2OrbitAttack,
	Boss2Split,
	Boss2Thunder,
	Boss3Dash,
	Boss3Charge,
	Boss3BigBeam,
	Boss3Summon,
	HealingItem,

	 Scene,			//(クリア・ゲームオーバーの音を用意したら、下のコメントを外す。Sound.cpp の Load にも読み込みを足す)
	 StageClear,   // ステージクリアのSE(クリア演出の最初で鳴らす)
	 GameOver,     // ゲームオーバーのSE(ゲームオーバー演出の最初で鳴らす)
	 Title,				//(タイトルの音を用意したら、下のコメントを外す。Sound.cpp の Load にも読み込みを足す)
	 TitleCharge,      // 発電機に当たって、ブーメランが帯電したとき
	 TitleLogoLight,   // 帯電したブーメランが当たって、ロゴが光ったとき
	 TitleThunder,     // ロゴの雷(必要なら。鳴らす場所は TitleEffect に足す)

	Count // 要素数を数えるため
};

// 2音同時再生など複合SEをまとめて呼びたい場合の定義
// 単体で鳴らすことはない場合
enum class ComplexSE {

};

// BGMの種類の定義
enum class BGM {
	Boss1,
	Boss2,
	Boss3,
	Title,   // タイトルのBGM(用意したら、コメントを外す。Sound.cpp の Load にも読み込みを足す)

	Count, // 要素数を数えるため
	None,  // 「何も再生していない」の状態
};

class Sound
{
public:
	// 音声データの読み込み（初期化時に1回呼ぶ）
	void Load();

	// 毎フレーム呼ぶ更新処理（BGMが意図せず止まった際の保険などが必要な場合用）
	void Update();

	// ---- SE関連 ----
	// 指定したSEを再生する
	void PlaySE(SE se, float volume = 0.2f, bool isLoop = false);
	// 複合SEを再生する
	void PlaySE(ComplexSE se, float volume = 0.2f);
	// 指定したSEを止める
	void StopSE(SE se);
	// 複合SEを止める
	void StopSE(ComplexSE se);
	// 再生中のすべてのSEを止める（シーン切り替え時などに便利）
	void StopAllSE();

	// ---- BGM関連 ----
	// BGMをループ再生する（すでに同じBGMが流れていたら何もしない）
	void PlayBGM(BGM bgm, float volume = 0.08f);
	// 現在流れているBGMを止める
	void StopBGM();
	// BGMの一時停止・再開
	void PauseBGM();
	void ResumeBGM();
	// 再生中のBGMの音量を変更する
	void SetBGMVolume(float volume);

private:

	// SEの音声データハンドル
	std::array<int, static_cast<size_t>(SE::Count)> seHandles_{};

	// SEの「再生中」ハンドル（初期値は -1）
	std::array<int, static_cast<size_t>(SE::Count)> seVoiceHandles_{};

	// BGMの音声データハンドル
	std::array<int, static_cast<size_t>(BGM::Count)> bgmHandles_{};

	// 現在再生中のBGMの種類と、その再生ハンドル
	BGM currentBGM_ = BGM::None;
	int currentBGMVoiceHandle_ = -1;

	//// ====BGMHandle====
	//int boss1BGM_{};
	//int boss2BGM_{};
	//int boss3BGM_{};

	//// ====BGMのプレイハンドル====
	//int boss1PlayHandle_{};
	//int boss2PlayHandle_{};
	//int boss3PlayHandle_{};

	//// ====SoundsEffects====
	//// UI
	//int cursorMovementSE_{};
	//int decisionSE_{};
	//int cancelSE_{};

};