#include "UI.h"
#include "InputDevice.h"
#include "player.h"
#include "weapon.h"
#include "EnemyCloud.h"		//雲の敵
#include "EnemySpark.h"   // 人型の敵
#include "EnemyCentipede.h"   // ムカデの敵
#include <Novice.h>


UIs* UIs_{};
ControllerUIs controllerUIs_;					// A = 0,B = 1,LB = 2,RB = 3,LT = 4,RT = 5
BarsUIs bars_;									// PLAYER = 0,BOLT = 1,FIRSTBOSS = 2,SECONDBOSS = 3,THIRDBOSS = 4,
KeyBoads keyBoads_;								// AKEY = 0,DAKEY = 1
Mouse Mouse_;									// SPACE = 0,LEFTCLICK = 1,RIGHTCLICK = 2,BOTHCLICK(両方) = 3
TriggerControllerAndKeyBoadUIs pressUIs_;		//OFF = 1,ON = 2

UIs::UIs(Vector2 possition, Vector2 Size)
	: pos_{ possition },
	size_{ Size },
	keyboadSize_{64.0f,64.0f},
	bossBarSize_{ 1252.0f,64.0f },//playerHpバーの大きさ
	playerBarSize_{ 416.0f,64.0f },//bossHpバーの大きさ
	boltBarSize_{ 256.0f,64.0f },//boltバーの大きさ
	AButtonPos_{ possition },					//Aボタン位置
	BButtonPos_{ possition },					//Bボタン位置
	LBButtonPos_{ possition.x,possition.y },	//LBボタン位置
	RBButtonPos_{ possition.x,possition.y },	//RBボタン位置
	LTButtonPos_{ possition },					//LTボタン位置
	RTButtonPos_{ possition },					//RTボタン位置
	AKeyPos_{ possition },						//Aキー位置
	DKeyPos_{ possition },						//Bキー位置
	SpaceKeyPos_{ possition },					//Spaceキー位置
	MousePos_{ possition },						//MouseUI位置
	bossHPFramePos_{ 360.0f,30.0f },				//BossHP位置
	playerHPFramePos_{ 20.0f,996.0f },				//playerHP位置
	boltFramePos_{ 20.0f,932.0f },					//boltHP位置
	halfSize_{ size_.x / 2.0f,size_.y / 2.0f }
{
}


void UIs::BottonPos() {
	if (controllerUIs_ == A) {
		Vector2 leftTop = { AButtonPos_.x ,AButtonPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			controllerUIGraphHandle_, 0xffffffff
		);
	}
	if (controllerUIs_ == B) {
		Vector2 leftTop = { BButtonPos_.x ,BButtonPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			controllerUIGraphHandle_, 0xffffffff
		);
	}
	if (controllerUIs_ == LB) {
		Vector2 leftTop = { LBButtonPos_.x ,LBButtonPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(leftTop.y - size_.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(rightTop.y - size_.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(leftBottom.y - size_.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(rightBottom.y - size_.y),
			static_cast<int>(size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			controllerUIGraphHandle_, 0xffffffff
		);
	}
	if (controllerUIs_ == RB) {
		Vector2 leftTop = { RBButtonPos_.x ,RBButtonPos_.y - size_.x };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(controllerUIs_-2) + 64), static_cast<int>(leftTop.y ) + 64,
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(controllerUIs_ - 2) + 64), static_cast<int>(rightTop.y ) + 64,
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(controllerUIs_ - 2) + 64), static_cast<int>(leftBottom.y ) + 64,
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(controllerUIs_ - 2) + 64), static_cast<int>(rightBottom.y ) + 64,
			static_cast<int>(size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			controllerUIGraphHandle_, 0xffffffff
		);
	}
	if (controllerUIs_ == LT) {
		Vector2 leftTop = { LTButtonPos_.x ,LTButtonPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			controllerUIGraphHandle_, 0xffffffff
		);
	}
	if (controllerUIs_ == RT) {
		Vector2 leftTop = { RTButtonPos_.x ,RTButtonPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(controllerUIs_ - 3) - 64), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(controllerUIs_ - 3) - 64), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(controllerUIs_ - 3) - 64), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(controllerUIs_ - 3)-64), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			controllerUIGraphHandle_, 0xffffffff
		);
	}
}
void UIs::KeyBoadAndMousePos() {
	if (keyBoads_ == AKEY) {
		Vector2 leftTop = { AKeyPos_.x ,AKeyPos_.y };
		Vector2 rightTop = { leftTop.x + keyboadSize_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + keyboadSize_.y };
		Vector2 rightBottom = { leftTop.x + keyboadSize_.x	,leftTop.y + keyboadSize_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightBottom.y),
			static_cast<int>(keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(keyboadSize_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(keyboadSize_.x), static_cast<int>(keyboadSize_.y),
			KeyBoadUIGraphHandle_, 0xffffffff
		);
	}
	if (keyBoads_ == DKEY) {
		Vector2 leftTop = { DKeyPos_.x ,DKeyPos_.y };
		Vector2 rightTop = { leftTop.x + keyboadSize_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + keyboadSize_.y };
		Vector2 rightBottom = { leftTop.x + keyboadSize_.x	,leftTop.y + keyboadSize_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightBottom.y),
			static_cast<int>(keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(keyboadSize_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(keyboadSize_.x), static_cast<int>(keyboadSize_.y),
			KeyBoadUIGraphHandle_, 0xffffffff
		);
	}
	if (keyBoads_ == SPACEKEY) {
		Vector2 leftTop = { SpaceKeyPos_.x ,SpaceKeyPos_.y };
		Vector2 rightTop = { leftTop.x + keyboadSize_.x * 2	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + keyboadSize_.y };
		Vector2 rightBottom = { leftTop.x + keyboadSize_.x * 2	,leftTop.y + keyboadSize_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightBottom.y),
			static_cast<int>(keyboadSize_.x * static_cast<int>(keyBoads_)), static_cast<int>(keyboadSize_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(keyboadSize_.x * 2 + 2), static_cast<int>(keyboadSize_.y),
			KeyBoadUIGraphHandle_, 0xffffffff
		);
	}
	if (
		Mouse_ == NONECLICK ||
		Mouse_ == LEFTCLICK ||
		Mouse_ == RIGHTCLICK ||
		Mouse_ == BOTHCLICK
		) {
		Vector2 leftTop = { MousePos_.x ,MousePos_.y - keyboadSize_.y };
		Vector2 rightTop = { leftTop.x + keyboadSize_.x * 2	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + keyboadSize_.y * 2 };
		Vector2 rightBottom = { leftTop.x + keyboadSize_.x * 2	,leftTop.y + keyboadSize_.y * 2 };
		Novice::DrawQuad(static_cast<int>(leftTop.x + keyboadSize_.x * static_cast<int>(5)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + keyboadSize_.x * static_cast<int>(5)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + keyboadSize_.x * static_cast<int>(5)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + keyboadSize_.x * static_cast<int>(5)), static_cast<int>(rightBottom.y),
			static_cast<int>(keyboadSize_.x * static_cast<int>(Mouse_)), 0,
			static_cast<int>(keyboadSize_.x), static_cast<int>(keyboadSize_.y),
			MouseUIGraphHandle_, 0xffffffff
		);
	}

}

void UIs::HPbarsPos(Player* player, Weapon* weapon, EnemySpark* Spark, EnemyCloud* Cloud, EnemyCentipede* Centipede, int scenes) {

	const float bossHp =
		(scenes == FIRSTBOSS) ? Spark->Hp() :
		(scenes == SECONDBOSS) ? Cloud->Hp() :
		Centipede->Hp();

	const float bossMaxHp =
		(scenes == FIRSTBOSS) ? Spark->MaxHp() :
		(scenes == SECONDBOSS) ? Cloud->MaxHp() :
		Centipede->MaxHp();


	// 割合計算と 0.0f～1.0f の範囲制限
	float	nowBossHpRatio = (bossMaxHp > 0.0f) ? (bossHp / bossMaxHp) : 0.0f;
	nowBossHpRatio = (nowBossHpRatio < 0.0f) ? 0.0f : (nowBossHpRatio > 1.0f) ? 1.0f : nowBossHpRatio;
	float allLostBossHp = 0;
	if (nowBossHpRatio < prevBossHpRatio_) {
		float lostRatio = prevBossHpRatio_ - nowBossHpRatio;
		grayBossRatio_ += lostRatio;
		allLostBossHp -= lostRatio;
		grayBossWaitFrames_ = 120; // 2秒待つ（60fps想定。1.5秒なら90、3秒なら180）
	}
	prevBossHpRatio_ = nowBossHpRatio;

	if (grayBossRatio_ > 0.0f) {
		if (grayBossWaitFrames_ > 0) {
			grayBossWaitFrames_--; // まだ数秒の待ち時間中
		}
		else {
			float shrinkSpeed = 0.004f; // 1フレームで減らす量（速さはここで調整）
			grayBossRatio_ -= shrinkSpeed;

			if (grayBossRatio_ < 0.0f) {
				grayBossRatio_ = 0.0f;
			}
		}
	}

	float totalBossGrayRatio = nowBossHpRatio + grayBossRatio_;
	float totalBossRadRatio = nowBossHpRatio + allLostBossHp;
	
	if (totalBossGrayRatio > 1.0f) { totalBossGrayRatio = 1.0f; }
	if (totalBossGrayRatio < 0.0f) { totalBossGrayRatio = 0.0f; }
	if (totalBossRadRatio > 1.0f) { totalBossRadRatio = 1.0f; }
	if (totalBossRadRatio < 0.0f) { totalBossRadRatio = 0.0f; }

	// 画面上の描画幅と、画像側の切り取り幅を「同じ totalRatio」で揃える（これで赤がぐにゅ〜ンと歪まない）
	const float innerMaxW = bossBarSize_.x;
	const float drawWidth = innerMaxW * totalBossGrayRatio;/*
	const int srcW = static_cast<int>((bossBarSize_.x - 44.0f) * totalRatio);*/
	
	const float playerHp = player->HP();

	const float playerMaxHp = player->HPMax();

	float	nowPlayerHpRatio = (playerMaxHp > 0.0f) ? (playerHp / playerMaxHp) : 0.0f;
	nowPlayerHpRatio = (nowPlayerHpRatio < 0.0f) ? 0.0f : (nowPlayerHpRatio > 1.0f) ? 1.0f : nowPlayerHpRatio;
	float allLostPlayerHp = 0;
	
	if (nowPlayerHpRatio < prevPlayerHpRatio_) {
		float lostRatio = prevPlayerHpRatio_ - nowPlayerHpRatio;
		grayPlayerRatio_ += lostRatio;
		allLostPlayerHp -= lostRatio;
		grayPlayerWaitFrames_ = 120; // 2秒待つ（60fps想定。1.5秒なら90、3秒なら180）
	}
	prevPlayerHpRatio_ = nowPlayerHpRatio;

	if (grayPlayerRatio_ > 0.0f) {
		if (grayPlayerWaitFrames_ > 0) {
			grayPlayerWaitFrames_--; // まだ数秒の待ち時間中
		}
		else {
			float shrinkSpeed = 0.004f; // 1フレームで減らす量（速さはここで調整）
			grayPlayerRatio_ -= shrinkSpeed;

			if (grayPlayerRatio_ < 0.0f) {
				grayPlayerRatio_ = 0.0f;
			}
		}
	}

	float totalPlayerGrayRatio = nowPlayerHpRatio + grayPlayerRatio_;
	float totalPlayerRadRatio = nowPlayerHpRatio + allLostPlayerHp;

	if (totalPlayerGrayRatio > 1.0f) { totalPlayerGrayRatio = 1.0f; }
	if (totalPlayerGrayRatio < 0.0f) { totalPlayerGrayRatio = 0.0f; }
	if (totalPlayerRadRatio > 1.0f) { totalPlayerRadRatio = 1.0f; }
	if (totalPlayerRadRatio < 0.0f) { totalPlayerRadRatio = 0.0f; }

	// 画面上の描画幅と、画像側の切り取り幅を「同じ totalRatio」で揃える（これで赤がぐにゅ〜ンと歪まない）
	const float innerPlayerMaxW = playerBarSize_.x;
	const float drawPlayerWidth = innerPlayerMaxW * totalPlayerGrayRatio;/*
	const int srcW = static_cast<int>((bossBarSize_.x - 44.0f) * totalRatio);*/

	
	Vector2 leftTop = { playerHPFramePos_.x ,playerHPFramePos_.y };
	Vector2 rightTop = { leftTop.x + playerBarSize_.x - 6	,leftTop.y };
	Vector2 leftBottom = { leftTop.x						,leftTop.y + playerBarSize_.y };
	Vector2 rightBottom = { leftTop.x + playerBarSize_.x - 6	,leftTop.y + playerBarSize_.y };

	Novice::DrawQuad(static_cast<int>(leftTop.x + 6), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x + 6), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x + 6), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x + 6), static_cast<int>(rightBottom.y),
		static_cast<int>(0), 0,
		static_cast<int>(playerBarSize_.x - 6), static_cast<int>(playerBarSize_.y),
		playerHPBlackGageUIGraphHandle_, 0xffffffff
	);
	leftTop = { playerHPFramePos_.x ,playerHPFramePos_.y };
	rightTop = { leftTop.x + playerBarSize_.x - 6		,leftTop.y };
	leftBottom = { leftTop.x							,leftTop.y + playerBarSize_.y };
	rightBottom = { leftTop.x + playerBarSize_.x - 6	,leftTop.y + playerBarSize_.y };

	Novice::DrawQuad(static_cast<int>(leftTop.x + 6), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x + 6), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x + 6), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x + 6), static_cast<int>(rightBottom.y),
		static_cast<int>(0), 0,
		static_cast<int>(playerBarSize_.x), static_cast<int>(playerBarSize_.y),
		playerHPBlackGageUIGraphHandle_, 0xffffffff
	);
	leftTop = { playerHPFramePos_.x  ,playerHPFramePos_.y };
	rightTop = { leftTop.x + drawPlayerWidth - 6 	,leftTop.y };
	leftBottom = { leftTop.x						,leftTop.y + playerBarSize_.y };
	rightBottom = { leftTop.x + drawPlayerWidth - 6	,leftTop.y + playerBarSize_.y };

	Novice::DrawQuad(//明るめの灰色:遅れて削れる体力
		static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		0, 0,
		static_cast<int>(playerBarSize_.x / 200), static_cast<int>(playerBarSize_.y),
		playerHPGrayGageUIGraphHandle_, 0xffffffff
	);

	leftTop = { playerHPFramePos_.x  ,playerHPFramePos_.y };
	rightTop = { leftTop.x + playerBarSize_.x * totalPlayerRadRatio - 6		,leftTop.y };
	leftBottom = { leftTop.x												,leftTop.y + playerBarSize_.y };
	rightBottom = { leftTop.x + playerBarSize_.x * totalPlayerRadRatio - 6	,leftTop.y + playerBarSize_.y };

	Novice::DrawQuad(//赤:残り体力
		static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		0, 0,
		static_cast<int>(playerBarSize_.x / 200), static_cast<int>(playerBarSize_.y),
		playerHPGreenGageUIGraphHandle_, 0xffffffff
	);
	leftTop = { playerHPFramePos_.x ,playerHPFramePos_.y };
	rightTop = { leftTop.x + playerBarSize_.x	,leftTop.y };
	leftBottom = { leftTop.x			,leftTop.y + playerBarSize_.y };
	rightBottom = { leftTop.x + playerBarSize_.x 	,leftTop.y + playerBarSize_.y };

	Novice::DrawQuad(static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		0, 0,
		static_cast<int>(playerBarSize_.x), static_cast<int>(playerBarSize_.y),
		playerHPBarUIGraphHandle_, 0xffffffff
	);



	leftTop = { boltFramePos_.x						,boltFramePos_.y };
	rightTop = { leftTop.x + boltBarSize_.x - 54	,leftTop.y };
	leftBottom = { leftTop.x						,leftTop.y + boltBarSize_.y };
	rightBottom = { leftTop.x + boltBarSize_.x - 54 ,leftTop.y + boltBarSize_.y };

	Novice::DrawQuad(static_cast<int>(leftTop.x + 54), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x + 54), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x + 54), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x + 54), static_cast<int>(rightBottom.y),
		static_cast<int>((boltBarSize_.x - 64) * (1 - weapon->ElectricGauge() / weapon->electric.gaugeMax)), 0,
		static_cast<int>(boltBarSize_.x - 64), static_cast<int>(boltBarSize_.y),
		boltBoomeranGageUIGraphHandle_, 0xffffffff
	);

	leftTop = { boltFramePos_.x					,boltFramePos_.y };
	rightTop = { leftTop.x + boltBarSize_.x 	,leftTop.y };
	leftBottom = { leftTop.x					,leftTop.y + boltBarSize_.y };
	rightBottom = { leftTop.x + boltBarSize_.x 	,leftTop.y + boltBarSize_.y };

	Novice::DrawQuad(static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		0, 0,
		static_cast<int>(boltBarSize_.x), static_cast<int>(boltBarSize_.y),
		boltBoomeranBarUIGraphHandle_, 0xffffffff
	);


	if (scenes == FIRSTBOSS) {
		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x - 24	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//空き（黒いところ）
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + 0), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + 0), static_cast<int>(rightBottom.y),
			static_cast<int>(0), 0,
			static_cast<int>(bossBarSize_.x / 4), static_cast<int>(bossBarSize_.y),
			bossHPConsumptionGageUIGraphHandle_, 0xffffffff
		);


		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + drawWidth - 24 	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + drawWidth - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//明るめの灰色:遅れて削れる体力
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x / 200), static_cast<int>(bossBarSize_.y),
			bossHPGrayGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x  * totalBossRadRatio - 24		,leftTop.y };
		leftBottom = { leftTop.x											,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x  * totalBossRadRatio - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//赤:残り体力
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x/200), static_cast<int>(bossBarSize_.y),
			bossHPRedGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x  ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x +24	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x + 24 	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x), static_cast<int>(bossBarSize_.y),
			firstBossHPBarUIGraphHandle_, 0xffffffff
		);
	}
	else if (scenes == SECONDBOSS) {
		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x - 24	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//空き（黒いところ）
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + 0), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + 0), static_cast<int>(rightBottom.y),
			static_cast<int>(0), 0,
			static_cast<int>(bossBarSize_.x / 4), static_cast<int>(bossBarSize_.y),
			bossHPConsumptionGageUIGraphHandle_, 0xffffffff
		);


		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + drawWidth - 24 	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + drawWidth - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//明るめの灰色:遅れて削れる体力
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x / 200), static_cast<int>(bossBarSize_.y),
			bossHPGrayGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x * totalBossRadRatio - 24		,leftTop.y };
		leftBottom = { leftTop.x											,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x * totalBossRadRatio - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//赤:残り体力
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x / 200), static_cast<int>(bossBarSize_.y),
			bossHPRedGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x  ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x + 24	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x + 24 	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x), static_cast<int>(bossBarSize_.y),
			secondBossHPBarUIGraphHandle_, 0xffffffff
		);
	}
	else if (scenes == THIRDBOSS) {
		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x - 24	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//空き（黒いところ）
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + 0), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + 0), static_cast<int>(rightBottom.y),
			static_cast<int>(0), 0,
			static_cast<int>(bossBarSize_.x / 4), static_cast<int>(bossBarSize_.y),
			bossHPConsumptionGageUIGraphHandle_, 0xffffffff
		);


		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + drawWidth - 24 	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + drawWidth - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//明るめの灰色:遅れて削れる体力
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x / 200), static_cast<int>(bossBarSize_.y),
			bossHPGrayGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x + 24 ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x * totalBossRadRatio - 24		,leftTop.y };
		leftBottom = { leftTop.x											,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x * totalBossRadRatio - 24	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(//赤:残り体力
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x / 200), static_cast<int>(bossBarSize_.y),
			bossHPRedGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x  ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x + 24	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x + 24 	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x), static_cast<int>(bossBarSize_.y),
			thirdBossHPBarUIGraphHandle_, 0xffffffff
		);
	}
#ifdef _DEBUG
#endif
}

void UIs::DashGagePos(Player* player, Camera& camera) {
	Vector2 leftTop = camera.WorldToScreen({ player->Pos().x ,player->Pos().y + playerDashGageSize_.y }) ;
	Vector2 rightTop = camera.WorldToScreen({ player->Pos().x + playerDashGageSize_.x - 2, player->Pos().y + playerDashGageSize_.y });
	Vector2 leftBottom = camera.WorldToScreen({ player->Pos().x,player->Pos().y + playerDashGageSize_.y + playerDashGageSize_.y });
	Vector2 rightBottom = camera.WorldToScreen({ player->Pos().x + playerDashGageSize_.x - 2, player->Pos().y + playerDashGageSize_.y + playerDashGageSize_.y });

	Novice::DrawQuad(static_cast<int>(leftTop.x + 2), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x + 2), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x + 2), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x + 2), static_cast<int>(rightBottom.y),

		static_cast<int>(playerDashGageSize_.x * (1 - player->DashCoolTimer_() / player->DashCoolTimerMax_())), 0,
		static_cast<int>(playerDashGageSize_.x - 2), static_cast<int>(playerDashGageSize_.y),
		playerDashGageUIGraphHandle_, 0xffffffff
	);

	leftTop = camera.WorldToScreen({ player->Pos().x ,player->Pos().y + playerDashGageSize_.y });
	rightTop = camera.WorldToScreen({ player->Pos().x + playerDashGageSize_.x, player->Pos().y + playerDashGageSize_.y });
	leftBottom = camera.WorldToScreen({ player->Pos().x,player->Pos().y + playerDashGageSize_.y + playerDashGageSize_.y });
	rightBottom = camera.WorldToScreen({ player->Pos().x + playerDashGageSize_.x, player->Pos().y + playerDashGageSize_.y + playerDashGageSize_.y });

	Novice::DrawQuad(static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		0, 0,
		static_cast<int>(playerDashGageSize_.x), static_cast<int>(playerDashGageSize_.y),
		playerDashGageFrameUIGraphHandle_, 0xffffffff
	);
}

void UIs::Show() {


	if (InputDevice::UsePad()) {//コントローラー操作の時


		/*if (Novice::IsPressButton(0, kPadButton8)) {//L1

			controllerUIs_ = LB;
			pressUIs_ = ON;
			this->BottonPos();


		}
		else {

			controllerUIs_ = LB;
			pressUIs_ = OFF;
			this->BottonPos();
		}
		if (Novice::IsPressButton(0, kPadButton14)) {//L2

			controllerUIs_ = LT;
			pressUIs_ = ON;
			this->BottonPos();
		}
		else {

			controllerUIs_ = LT;
			pressUIs_ = OFF;
			this->BottonPos();


		}*/



		if (Novice::IsPressButton(0, kPadButton9)) {//R1を押したら

			controllerUIs_ = RB;
			pressUIs_ = ON;
			this->BottonPos();
		}
		else {

			controllerUIs_ = RB;
			pressUIs_ = OFF;
			this->BottonPos();


		}if (Novice::IsPressButton(0, kPadButton15)) {//R2を押したら

			controllerUIs_ = RT;
			pressUIs_ = ON;
			this->BottonPos();
		}
		else {

			controllerUIs_ = RT;
			pressUIs_ = OFF;
			this->BottonPos();

		}

		if (InputDevice::IsPressButton(kPadButton10)) {//Aボタン

			controllerUIs_ = A;
			pressUIs_ = ON;
			this->BottonPos();
		}
		else {
			controllerUIs_ = A;
			pressUIs_ = OFF;
			this->BottonPos();
		}
		/*if (InputDevice::IsPressButton(kPadButton11)) {//Bボタン

			controllerUIs_ = B;
			pressUIs_ = ON;
			this->BottonPos();
		}
		else {
			controllerUIs_ = B;
			pressUIs_ = OFF;
			this->BottonPos();
		}*/
	}
	else {
		if (Novice::CheckHitKey(DIK_A)) {//Aキー押されたら

			keyBoads_ = AKEY;
			pressUIs_ = ON;
			this->KeyBoadAndMousePos();
		}
		else {
			keyBoads_ = AKEY;
			pressUIs_ = OFF;
			this->KeyBoadAndMousePos();
		}
		if (Novice::CheckHitKey(DIK_D)) {//SPACEキー押されたら

			keyBoads_ = DKEY;
			pressUIs_ = ON;
			this->KeyBoadAndMousePos();
		}
		else {
			keyBoads_ = DKEY;
			pressUIs_ = OFF;
			this->KeyBoadAndMousePos();
		}
		if (Novice::CheckHitKey(DIK_SPACE)) {//SPACEキー押されたら

			keyBoads_ = SPACEKEY;
			pressUIs_ = ON;
			this->KeyBoadAndMousePos();
		}
		else {
			keyBoads_ = SPACEKEY;
			pressUIs_ = OFF;
			this->KeyBoadAndMousePos();
		}

		if (InputDevice::IsPressMouse(0) && InputDevice::IsPressMouse(1)) {//両方

			Mouse_ = BOTHCLICK;
			this->KeyBoadAndMousePos();
		}
		else if (InputDevice::IsPressMouse(0)) {
			Mouse_ = LEFTCLICK;
			this->KeyBoadAndMousePos();
		}
		else if (InputDevice::IsPressMouse(1)) {
			Mouse_ = RIGHTCLICK;
			this->KeyBoadAndMousePos();
		}
		else {
			Mouse_ = NONECLICK;
			this->KeyBoadAndMousePos();
		}
	}

}

