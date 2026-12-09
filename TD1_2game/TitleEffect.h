#pragma once
#include "Vector2.h"
#include "Collision.h"
#include <vector>

class Camera;

// タイトル画面の「暗い部屋・発電機・ロゴの点灯・雷」をまとめて扱う
//   流れ: 暗い部屋 → 発電機にブーメランを当てて帯電 → 帯電したブーメランをロゴに当てる → ロゴが光る(雷が散らばる・部屋が少し明るくなる)
//         → 数秒後にメニューが出る
//   プレイヤーとブーメランの動きは main.cpp(ゲームと同じ処理)。ここは、見た目と「ロゴが光ったか」の記憶だけ
//
// 座標はすべてワールド座標(Y上向き・地面が Y=0)。画面に描くときだけ、カメラで変換する
// 位置・大きさ・明るさ・時間は、下の kXxx の数値を書き換えるだけで変えられる
class TitleEffect
{
public:
	// ================= 調整用の数値 =================

	// ---- 画面 ----
	static constexpr int kScreenWidth = 1920;
	static constexpr int kScreenHeight = 1080;

	// ---- ロゴ ----
	static constexpr float kLogoWidth = 1016.0f;       // 画像の大きさ
	static constexpr float kLogoHeight = 352.0f;
	static constexpr float kLogoCenterX = 960.0f;      // 中心(左右の真ん中)
	static constexpr float kLogoCenterY = 466.0f;      // 中心の高さ(地面から)
	static constexpr int kLogoUnlitAlpha = 50;         // 光る前のロゴの濃さ(0〜255)
	static constexpr unsigned int kLogoLitColor = 0xFFF4C0; // 光った後のロゴの色(0xRRGGBB)
	static constexpr int kLogoLitAlpha = 255;          // 光った後のロゴの濃さ(0〜255)
	static constexpr int kLogoFadeFrames = 20;         // 光ってから、ロゴがはっきり見えるまでの時間

	// ---- 発電機(プラグ) ----
	static constexpr float kPlugWidth = 56.0f;         // 幅
	static constexpr float kPlugHeight = 128.0f;       // 高さ
	static constexpr float kPlugCenterX = 1500.0f;     // 中心のX(地面に置く)
	static constexpr float kPlugGlowOffsetFromTop = 20.0f; // 画像の上端から光る中心までの距離(px)
	static constexpr int kPlugGlowAlpha = 190;         // 常にバチバチ光る明るさ(0〜255)
	static constexpr float kPlugGlowRadius = 100.0f;   // 光の半径(px)

	// ---- 暗さ ----
	static constexpr int kDarkAlphaUnlit = 215;        // 光る前の暗さ(0〜255。大きいほど暗い)
	static constexpr int kDarkAlphaLit = 140;          // 光ったあとの暗さ(少し明るくなる)
	static constexpr int kDarkFadeFrames = 90;         // 明るくなるまでの時間
	static constexpr unsigned int kActorTintUnlit = 0x8890A8FF;   // 暗いときの、プレイヤー・ブーメランの色の暗さ(0xRRGGBBAA)

	// ---- 光(加算合成) ----
	static constexpr unsigned int kChargedGlowColor = 0xFFE060;   // 帯電したブーメランの光の色(0xRRGGBB)
	static constexpr int kChargedGlowAlpha = 210;				  // 帯電したブーメランの光
	static constexpr float kChargedGlowRadius = 110.0f;			  // ブーメランの光の半径
	static constexpr unsigned int kLogoGlowColor = 0xFFF4C0;      // ロゴの光の色
	static constexpr int kLogoGlowAlpha = 230;					  // ロゴの近くを強く照らす光の明るさ
	static constexpr float kLogoGlowRadius = 760.0f;              // ロゴの光の半径(近くを強く照らす)
	static constexpr int kLogoWideGlowAlpha = 90;				  // 周りを広くうすく照らす光の明るさ
	static constexpr float kLogoWideGlowRadius = 1300.0f;         // ロゴの光の半径(広く、うすく)
	static constexpr int kLogoGlowGrowFrames = 30;                // 光が広がるまでの時間
	static constexpr int kFlashFrames = 24;                       // 光った瞬間のフラッシュの長さ
	static constexpr int kFlashAlpha = 200;                       // フラッシュの明るさ(0〜255)

	// ---- 雷 ----
	static constexpr int kThunderFrameCount = 4;       // 雷の画像のコマ数(横に並ぶ)
	static constexpr int kThunderFrameSize = 40;       // 1コマの大きさ(px)
	static constexpr int kThunderTickFrames = 4;       // 1コマを出すフレーム数(小さいほど速くパチパチする)
	static constexpr int kThunderMinLoops = 1;         // 1つの雷が、4コマを何周するか
	static constexpr int kThunderMaxLoops = 2;
	static constexpr float kThunderMinScale = 2.0f;    // 大きさの倍率(40px の何倍か)
	static constexpr float kThunderMaxScale = 6.0f;
	static constexpr float kThunderDrift = 1.5f;       // 外へ広がる速さ(px/フレーム)
	static constexpr float kThunderAngleNoise = 0.7f;  // 外向きからの角度のばらつき(ラジアン)
	static constexpr float kSpawnAreaRatio = 0.4f;     // 雷が出る楕円(ロゴの中心から)。ロゴの大きさの半分に対する割合
	static constexpr int kBurstCount = 26;             // 光った瞬間に出す数
	static constexpr int kBurstDelayFrames = 24;       // その数を、これだけの時間にばらけさせる
	static constexpr int kIdleSpawnMinFrames = 20;     // 光ったあと、時々出す間隔
	static constexpr int kIdleSpawnMaxFrames = 50;
	static constexpr int kIdleSpawnMinCount = 1;       // 一度に出す数
	static constexpr int kIdleSpawnMaxCount = 3;
	static constexpr int kThunderFadeFrames = 6;       // 消える前に薄くなる時間
	static constexpr int kThunderMax = 80;             // 同時に存在できる数(安全装置)

	// ---- メニュー ----
	static constexpr int kMenuDelayFrames = 180;       // ロゴが光ってから、メニューが出るまでの時間(180 = 3秒)
	static constexpr int kMenuFadeFrames = 30;         // メニューが濃くなる時間

	// ================= 使い方 =================

	// 最初に1回。画像のハンドルを渡す
	//   plugImageSize: 発電機の画像の大きさ(正方形のpx。仮に白い1x1の画像を使うときは 1)
	void Init(int logoTexture, int thunderTexture, int lightTexture, int plugTexture, int plugImageWidth, int plugImageHeight);

	// private内: メンバ変数を幅・高さに変更
	int plugImageWidth_ = 56;
	int plugImageHeight_ = 128;

	// タイトルに入るたびに呼ぶ。keepLit: true なら、ロゴは光ったまま(クレジットなどから戻ったとき)
	void Reset(bool keepLit);

	// 毎フレーム呼ぶ
	void Update();

	// ブーメランがロゴに当たったときに呼ぶ(すでに光っていたら何もしない)
	void LightUp();
	bool IsLit() const { return isLit_; }
	// 光ってからのフレーム数(光っていないときは 0)
	int LitFrames() const { return litFrames_; }
	// メニューを出してよいか(光ってから数秒たったか。光ったまま戻ってきたときは、すぐ true)
	bool IsMenuReady() const { return isLit_ && litFrames_ >= kMenuDelayFrames; }
	// メニューの濃さ(0〜255)
	int MenuAlpha() const;

	// 当たり判定(ワールド座標)
	Rect LogoRect() const;
	Rect PlugRect() const;

	// プレイヤー・ブーメランを描くときの色(暗いと少し暗く、光ったあとは白)
	unsigned int ActorTint() const;

	// ---- 描画(この順に呼ぶ) ----
	void DrawPlug(const Camera& camera) const;                   // 1. 発電機(暗さの前に描く)
	void DrawDarkness() const;                                   // 2. 暗さ
	void DrawThunders(const Camera& camera) const;               // 3. 雷(ロゴの背面)
	void DrawLogo(const Camera& camera) const;                   // 4. ロゴ
	// 5. プレイヤー・ブーメランを描いたあとに、光とフラッシュ
	//    hasWeapon: ブーメランが飛んでいるか / weaponCharged: 帯電しているか
	void DrawLights(const Camera& camera, const Vector2& playerCenter, const Vector2& weaponCenter, bool hasWeapon, bool weaponCharged) const;

	// 光った後のロゴの色をプログラムから変更する(0xRRGGBB)
	void SetLogoLitColor(unsigned int rgb) { logoLitColor_ = rgb & 0xFFFFFFu; }

private:
	struct Thunder {
		Vector2 center;     // 中心(ワールド座標)
		Vector2 drift;      // 1フレームの移動
		float angle;        // 画像の向き
		float scale;
		int delay;          // 出始めるまでの待ち(フレーム)
		int age;            // 出てからの経過(フレーム)
		int life;           // 消えるまでの長さ(フレーム)
	};

	void SpawnThunder(int delay);
	void DrawGlow(const Camera& camera, const Vector2& worldCenter, float radius, unsigned int rgb, int alpha) const;

	int logoTexture_ = -1;
	int thunderTexture_ = -1;
	int lightTexture_ = -1;
	int plugTexture_ = -1;
	int plugImageSize_ = 64;

	bool isLit_ = false;
	int litFrames_ = 0;
	int spawnTimer_ = 0;
	int plugFlickerTimer_ = 0;
	float plugFlicker_ = 1.0f;
	int totalFrames_ = 0;
	std::vector<Thunder> thunders_;

	unsigned int logoLitColor_ = kLogoLitColor;

};