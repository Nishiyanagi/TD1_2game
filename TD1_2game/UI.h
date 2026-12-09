#pragma once
#include "Vector2.h"
#include "player.h"
#include "EnemyCloud.h"		//雲の敵
#include "EnemySpark.h"   // 人型の敵
#include "EnemyCentipede.h"   // ムカデの敵
#include <Novice.h>

enum ControllerUIs {// A = 0,B = 1,LB = 2,RB = 3,LT = 4,RT = 5

	A = 0,
	B = 1,
	LB = 2,
	RB = 3,
	LT = 4,
	RT = 5,
};
enum KeyBoads {// A = 0,D = 1
	
	AKEY = 0,
	DKEY = 1,
	SPACEKEY = 2,
};
enum Mouse {// SPACE = 0,LEFTCLICK = 1,RIGHTCLICK = 2,BOTHCLICK(両方) = 3
	
	NONECLICK =0,
	LEFTCLICK = 1,
	RIGHTCLICK = 2,
	BOTHCLICK = 3
	
};
enum TriggerControllerAndKeyBoadUIs {
	
	OFF = 0,
	ON = 1
};
enum BarsUIs {// PLAYER ,FIRSTBOSS ,SECONDBOSS ,THIRDBOSS ,BOLT 

	PLAYER ,
	BOLT,
	FIRSTBOSS ,
	SECONDBOSS ,
	THIRDBOSS,

};

class UIs
{
public:
	UIs(Vector2 possition ,Vector2 Size);
	void DashGagePos(Player* player, Camera& camera);
	void HPbarsPos(Player* player, Weapon* weapon, EnemySpark* Spark, EnemyCloud* Cloud, EnemyCentipede* Centipede, int scenes);
	void Show();
	void BottonPos();
	void KeyBoadAndMousePos();



private:

	Vector2 pos_{  };//位置
	Vector2 AButtonPos_{  };//Aボタン位置
	Vector2 BButtonPos_{  };//Bボタン位置
	Vector2 LBButtonPos_{  };//LBボタン位置
	Vector2 RBButtonPos_{  };//RBボタン位置
	Vector2 LTButtonPos_{  };//LTボタン位置
	Vector2 RTButtonPos_{  };//RTボタン位置
	Vector2 AKeyPos_{  };//Aキー位置
	Vector2 DKeyPos_{  };//Bキー位置
	Vector2 SpaceKeyPos_{  };//Spaceキー位置
	Vector2 MousePos_{  };//MouseUI位置
	Vector2 bossHPFramePos_{160.0f,30.0f};//BossHP位置
	Vector2 playerHPFramePos_{ 20.0f,996.0f };//playerHP位置
	Vector2 boltFramePos_{ 20.0f,932.0f };//boltHP位置
	
	Vector2 size_{};//大きさ
	Vector2 keyboadSize_{};//大きさ
	Vector2 halfSize_{};//半分の大きさ
	Vector2 bossBarSize_{1252.0f,64.0f};//バーの大きさ
	Vector2 playerBarSize_{416.0f,64.0f};//バーの大きさ
	Vector2 playerDashGageSize_{ 64.0f,16.0f };//ダッシュゲージの大きさ
	Vector2 boltBarSize_{256.0f,64.0f};//バーの大きさ

	
	float grayBossRatio_ = 0.0f;// 灰色分の残り割合（ダメージを受けた分だけ増えて数秒後に 0 まで減っていく）
	float grayPlayerRatio_ = 0.0f;// 灰色分の残り割合（ダメージを受けた分だけ増えて数秒後に 0 まで減っていく）
	
	int grayBossWaitFrames_ = 0;// 数秒待つための残りフレーム数
	int grayPlayerWaitFrames_ = 0;// 数秒待つための残りフレーム数
	
	float prevBossHpRatio_ = 1.0f;// 前のフレームのボスHP割合
	float prevPlayerHpRatio_ = 1.0f;// 前のフレームのプレイヤーHP割合

	int controllerUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/ControllerUI.png") };
	int KeyBoadUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/KeyBoadUI.png") };
	int MouseUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/MouseUI.png") };
	
	int firstBossHPBarUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/Boss1HP.png") };
	int secondBossHPBarUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/Boss2HP.png") };
	int thirdBossHPBarUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/Boss3HP.png") };
	int bossHPRedGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/BossHPRedBar.png") };
	int bossHPGrayGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/BossHPGrayBar.png") };
	int bossHPConsumptionGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/BossHPGageBlack.png") };
	
	int playerHPBarUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/PlayerHP.png") };
	int playerHPGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/PlayerHPBar.png") };

	int playerDashGageFrameUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/dashGageFrame.png") };
	int playerDashGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/dashGage.png") };
	
	int playerHPGreenGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/PlayerGreenHPBar.png") };
	int playerHPGrayGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/PlayerGrayHPBar.png") };
	int playerHPBlackGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/PlayerBlackHPBar.png") };
	
	int boltBoomeranBarUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/boltFrame.png") };
	int boltBoomeranGageUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/gage/boltCharge.png") };
	
};

