#include "UI.h"
#include "InputDevice.h"
#include "player.h"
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
		Vector2 leftTop = { RBButtonPos_.x ,RBButtonPos_.y };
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
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(controllerUIs_ - 2)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(controllerUIs_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			controllerUIGraphHandle_, 0xffffffff
		);
	}
}
void UIs::KeyBoadAndMousePos() {
	if (keyBoads_ == AKEY) {
		Vector2 leftTop = { AKeyPos_.x ,AKeyPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(keyBoads_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			KeyBoadUIGraphHandle_, 0xffffffff
		);
	}
	if (keyBoads_ == DKEY) {
		Vector2 leftTop = { DKeyPos_.x ,DKeyPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(keyBoads_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			KeyBoadUIGraphHandle_, 0xffffffff
		);
	}
	if (keyBoads_ == SPACEKEY) {
		Vector2 leftTop = { SpaceKeyPos_.x ,SpaceKeyPos_.y };
		Vector2 rightTop = { leftTop.x + size_.x * 2	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y };
		Vector2 rightBottom = { leftTop.x + size_.x * 2	,leftTop.y + size_.y };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(keyBoads_)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(keyBoads_)), static_cast<int>(size_.y * static_cast<int>(pressUIs_)),
			static_cast<int>(size_.x * 2 + 2), static_cast<int>(size_.y),
			KeyBoadUIGraphHandle_, 0xffffffff
		);
	}
	if (
		Mouse_ == NONECLICK ||
		Mouse_ == LEFTCLICK ||
		Mouse_ == RIGHTCLICK ||
		Mouse_ == BOTHCLICK
		) {
		Vector2 leftTop = { MousePos_.x ,MousePos_.y - size_.y };
		Vector2 rightTop = { leftTop.x + size_.x * 2	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + size_.y * 2 };
		Vector2 rightBottom = { leftTop.x + size_.x * 2	,leftTop.y + size_.y * 2 };
		Novice::DrawQuad(static_cast<int>(leftTop.x + size_.x * static_cast<int>(5)), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + size_.x * static_cast<int>(5)), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + size_.x * static_cast<int>(5)), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + size_.x * static_cast<int>(5)), static_cast<int>(rightBottom.y),
			static_cast<int>(size_.x * static_cast<int>(Mouse_)), 0,
			static_cast<int>(size_.x), static_cast<int>(size_.y),
			MouseUIGraphHandle_, 0xffffffff
		);
	}

}

void UIs::HPbarsPos(Player* player, EnemySpark* Spark, EnemyCloud* Cloud, EnemyCentipede* Centipede, int scenes) {
	if (bars_ == PLAYER) {
		Vector2 leftTop = { playerHPFramePos_.x ,playerHPFramePos_.y };
		Vector2 rightTop = { leftTop.x + playerBarSize_.x - 6	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + playerBarSize_.y };
		Vector2 rightBottom = { leftTop.x + playerBarSize_.x - 6	,leftTop.y + playerBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x + 6), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + 6), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + 6), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + 6), static_cast<int>(rightBottom.y),
			static_cast<int>(playerBarSize_.x * (1 - player->HP() / player->HPMax())), 0,
			static_cast<int>(playerBarSize_.x - 6), static_cast<int>(playerBarSize_.y),
			playerHPGageUIGraphHandle_, 0xffffffff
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

	}
	if (bars_ == BOLT) {

	}

	if (scenes == FIRSTBOSS) {
		Vector2 leftTop = { bossHPFramePos_.x ,bossHPFramePos_.y };
		Vector2 rightTop = { leftTop.x + bossBarSize_.x - 44	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		Vector2 rightBottom = { leftTop.x + bossBarSize_.x - 44	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x + 24), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + 24), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + 24), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + 24), static_cast<int>(rightBottom.y),
			static_cast<int>(bossBarSize_.x * (1 - Spark->Hp() / Spark->MaxHp())), 0,
			static_cast<int>(bossBarSize_.x - 44), static_cast<int>(bossBarSize_.y),
			bossHPGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x 	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x 	,leftTop.y + bossBarSize_.y };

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
		Vector2 leftTop = { bossHPFramePos_.x ,bossHPFramePos_.y };
		Vector2 rightTop = { leftTop.x + bossBarSize_.x - 44	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		Vector2 rightBottom = { leftTop.x + bossBarSize_.x - 44	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x + 24), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + 24), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + 24), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + 24), static_cast<int>(rightBottom.y),
			static_cast<int>(bossBarSize_.x * (1 - Cloud->Hp() / Cloud->MaxHp())), 0,
			static_cast<int>(bossBarSize_.x - 44.0f), static_cast<int>(bossBarSize_.y),
			bossHPGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x 	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x 	,leftTop.y + bossBarSize_.y };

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
		Vector2 leftTop = { bossHPFramePos_.x ,bossHPFramePos_.y };
		Vector2 rightTop = { leftTop.x + bossBarSize_.x - 44	,leftTop.y };
		Vector2 leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		Vector2 rightBottom = { leftTop.x + bossBarSize_.x - 44	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x + 24), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x + 24), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x + 24), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x + 24), static_cast<int>(rightBottom.y),
			static_cast<int>(bossBarSize_.x * (1 - Centipede->Hp() / Centipede->MaxHp())), 0,
			static_cast<int>(bossBarSize_.x - 44.0f), static_cast<int>(bossBarSize_.y),
			bossHPGageUIGraphHandle_, 0xffffffff
		);

		leftTop = { bossHPFramePos_.x ,bossHPFramePos_.y };
		rightTop = { leftTop.x + bossBarSize_.x 	,leftTop.y };
		leftBottom = { leftTop.x			,leftTop.y + bossBarSize_.y };
		rightBottom = { leftTop.x + bossBarSize_.x 	,leftTop.y + bossBarSize_.y };

		Novice::DrawQuad(static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			0, 0,
			static_cast<int>(bossBarSize_.x), static_cast<int>(bossBarSize_.y),
			thirdBossHPBarUIGraphHandle_, 0xffffffff
		);
	}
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


		if (Novice::IsPressButton(0, kPadButton8)) {//L1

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


		}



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
		if (InputDevice::IsPressButton(kPadButton11)) {//Bボタン

			controllerUIs_ = B;
			pressUIs_ = ON;
			this->BottonPos();
		}
		else {
			controllerUIs_ = B;
			pressUIs_ = OFF;
			this->BottonPos();
		}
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
