#pragma once
#include "Vector2.h"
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

class UIs
{
public:
	UIs(Vector2 possition ,Vector2 Size);
	;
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
	
	Vector2 size_{};//大きさ
	Vector2 halfSize_{};//半分の大きさ

	int controllerUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/ControllerUI.png") };
	int KeyBoadUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/KeyBoadUI.png") };
	int MouseUIGraphHandle_{ Novice::LoadTexture("./Resources/Images/UI/MouseUI.png") };
	
};

