#include <Novice.h>
#include "Player.h"
#include "Pad.h"
#include "UI.h"
#include "effect.h"
#include "Weapon.h"
#include "Vector2.h"
#include "Theta.h"
#include "Line.h"
#include "EnemyCloud.h"
#include "EnemySpark.h"   // 人型の敵
#include "EnemyCentipede.h"   // ムカデの敵
#include "Random.h"
#include "Collision.h"
#include "Cooldown.h"
#include "Camera.h"   // 追加
#include "World.h"    // 追加
#include "HealFlask.h"    // 追加(回復)
#include "HealDrop.h"     // 追加(回復)
#include "RegenEffect.h"  // 追加(回復)
#include "Sound.h"
#include "ResultMenu.h"   // 追加(クリア・ゲームオーバーのメニュー)
#include "PauseScenes.h"   // 追加(ポーズのメニュー)
#include "TitleMenu.h"     // 追加(タイトルのメニュー)
#include "TitleEffect.h"   // 追加(タイトルの暗い部屋・ロゴの点灯・雷)
#include <vector>        // 追加(回復)
#include <algorithm>     // 追加(回復)
#include <math.h>         // 追加(弾の回転の描画: cosf / sinf)
#include "InputDevice.h"  // 追加(操作デバイスの切り替え)
#ifdef USE_IMGUI
#include <imgui.h>
#endif

const int kWindowWidth = 1920;   // 追加
const int kWindowHeight = 1080;  // 追加

// ステージ全体の幅(kWorldWidth)まで伸ばす
Line* line = new Line(Vector2(0.0f, 0.0f), Vector2(kWorldWidth, 0.0f));

Pads* pad = new Pads;

const char kWindowTitle[] = "1206_ボルターン";

// ワールド座標の矩形(pos は左上・Y上向き)をカメラ越しに描画する
static void DrawWorldBox(const Camera& camera, const Vector2& pos, const Vector2& size, const int graphHandle, const int images, int frameCount, bool isFlipx, unsigned int color, float scale = 1.0f)
{
	int FPS = 60;
	int AnimSwittingFrame = FPS / images; // アニメーションが切り替えられるフレームの数
	int AnimCount = (frameCount / AnimSwittingFrame) % images; // 念のため剰余を取ると安全です

	// scale: 中心はそのままで、描く大きさだけを変える(画像の切り出しは変えない)
	const Vector2 drawSize = { size.x * scale, size.y * scale };
	const Vector2 drawPos = { pos.x + (size.x - drawSize.x) * 0.5f, pos.y - (size.y - drawSize.y) * 0.5f };
	const Vector2 leftTop = camera.WorldToScreen(drawPos);
	const Vector2 rightTop = camera.WorldToScreen({ drawPos.x + drawSize.x, drawPos.y });
	const Vector2 leftBottom = camera.WorldToScreen({ drawPos.x, drawPos.y - drawSize.y });
	const Vector2 rightBottom = camera.WorldToScreen({ drawPos.x + drawSize.x, drawPos.y - drawSize.y });

	if (!isFlipx) {
		// 通常描画（元画像通り：左向き）
		Novice::DrawQuad(
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
			static_cast<int>(size.x * AnimCount), 0,
			static_cast<int>(size.x), static_cast<int>(size.y),
			graphHandle, color);
	}
	else {
		// 左右反転描画（右向き）：左と右の頂点を入れ替えて渡す
		Novice::DrawQuad(
			static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),       // 左上の位置に「右上」の座標を渡す
			static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),         // 右上の位置に「左上」の座標を渡す
			static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y), // 左下の位置に「右下」の座標を渡す
			static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),   // 右下の位置に「左下」の座標を渡す
			static_cast<int>(size.x * AnimCount), 0,
			static_cast<int>(size.x), static_cast<int>(size.y),
			graphHandle, color);
	}
}

// ワールド座標の回転した長方形(中心・大きさ・角度)をカメラ越しに描画する
// size.x が角度の向きの長さ、size.y が幅。angle は 0 が右向きで、反時計回りが正(Y上向きのワールド座標)
static void DrawWorldRotatedBox(const Camera& camera, const Vector2& center, const Vector2& size, float angle, const int graphHandle, const int images, int frameCount, unsigned int color)
{
	int FPS = 60;
	int AnimSwittingFrame = FPS / images;//アニメーションが切り替えられるフレームの数
	int AnimCount = frameCount / AnimSwittingFrame;

	const float c = cosf(angle);
	const float s = sinf(angle);
	const float hl = size.x * 0.5f;
	const float hw = size.y * 0.5f;

	// 角度の向き(u)と、その垂直(v)に沿った四隅(DrawWorldBox と同じ並び: 左上・右上・左下・右下)
	const Vector2 leftTop = camera.WorldToScreen({ center.x - c * hl - s * hw, center.y - s * hl + c * hw });
	const Vector2 rightTop = camera.WorldToScreen({ center.x + c * hl - s * hw, center.y + s * hl + c * hw });
	const Vector2 leftBottom = camera.WorldToScreen({ center.x - c * hl + s * hw, center.y - s * hl - c * hw });
	const Vector2 rightBottom = camera.WorldToScreen({ center.x + c * hl + s * hw, center.y + s * hl - c * hw });

	Novice::DrawQuad(
		static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		static_cast<int>(size.x * AnimCount), 0, static_cast<int>(size.x), static_cast<int>(size.y), graphHandle, color);
}

// 杖(先端が上向きの画像)を、先端が angle の向きになるように回して、カメラ越しに描画する
// center: 画像の中心 / angle: 先端が向く角度(0 が右向き、反時計回りが正。Y上向きのワールド座標)
static void DrawWorldStaff(const Camera& camera, const Vector2& center, const Vector2& size, float angle, const int graphHandle, unsigned int color, float scale = 1.0f)
{
	const float ux = cosf(angle);   // 画像の「上」(先端の向き)
	const float uy = sinf(angle);
	const float rx = uy;            // 画像の「右」(上を時計回りに90度回した向き)
	const float ry = -ux;
	const float hw = size.x * 0.5f * scale;   // scale: 描く大きさだけを変える(画像の切り出しは変えない)
	const float hh = size.y * 0.5f * scale;

	// 四隅(DrawWorldBox と同じ並び: 左上・右上・左下・右下)
	const Vector2 leftTop = camera.WorldToScreen({ center.x - rx * hw + ux * hh, center.y - ry * hw + uy * hh });
	const Vector2 rightTop = camera.WorldToScreen({ center.x + rx * hw + ux * hh, center.y + ry * hw + uy * hh });
	const Vector2 leftBottom = camera.WorldToScreen({ center.x - rx * hw - ux * hh, center.y - ry * hw - uy * hh });
	const Vector2 rightBottom = camera.WorldToScreen({ center.x + rx * hw - ux * hh, center.y + ry * hw - uy * hh });

	Novice::DrawQuad(
		static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		0, 0, static_cast<int>(size.x), static_cast<int>(size.y), graphHandle, color);
}

// ワールド座標の線分をカメラ越しに描画する
#ifdef _DEBUG

			// 仮背景
			//Novice::DrawBox(0, 0, kWindowWidth, kWindowHeight, 0.0f, 0x90ee90FF, kFillModeSolid);

			// 【仮】スクロールが分かりやすいよう、ステージに縦線を引く(不要になったら消してください)
static void DrawWorldLine(const Camera& camera, const Vector2& start, const Vector2& end, unsigned int color)
{
	const Vector2 s = camera.WorldToScreen(start);
	const Vector2 e = camera.WorldToScreen(end);

	Novice::DrawLine(
		static_cast<int>(s.x), static_cast<int>(s.y),
		static_cast<int>(e.x), static_cast<int>(e.y), color);
}

#endif // DEBUG

// ワールド座標の円(中心・半径)をカメラ越しに描画する(カメラの拡大率は1なので、半径はそのまま)
//static void DrawWorldCircle(const Camera& camera, const Vector2& center, float radius, unsigned int color)
//{
//	const Vector2 s = camera.WorldToScreen(center);
//	Novice::DrawEllipse(
//		static_cast<int>(s.x), static_cast<int>(s.y),
//		static_cast<int>(radius), static_cast<int>(radius),
//		0.0f, color, kFillModeSolid);
//}

// ---- ブーメランの予測線の設定(ここを変えると見た目が変わる) ----
constexpr unsigned int kPredictionColor = 0xFFFFFF00;   // 色(0xRRGGBB00。下2桁は 00 のまま。白 FFFFFF / 水色 80E0FF / 黄 FFE040 など)
constexpr int kPredictionStartAlpha = 180;               // 手前の点の濃さ(0〜255。255 で不透明)
constexpr int kPredictionEndAlpha = 50;                  // 一番先の点の濃さ
constexpr float kPredictionStartSize = 8.0f;             // 手前の点の大きさ(画面のpx)
constexpr float kPredictionEndSize = 4.0f;               // 一番先の点の大きさ
constexpr float kPredictionSpacing = 20.0f;              // 点の間隔(px)
constexpr int kPredictionImageSize = 8;                  // 画像の大きさ(px。画像を変えたときだけ)

// ブーメランの予測線の点を描画する。画像は 8x8 の白い丸。先へ行くほど小さく、薄くなる
// dots: 手前(プレイヤー側)から順に並んだ点の中心(ワールド座標)
static void DrawPredictionDots(const Camera& camera, const std::vector<Vector2>& dots, int graphHandle)
{
	const size_t count = dots.size();
	for (size_t i = 0; i < count; ++i) {
		const float t = (count <= 1) ? 0.0f : static_cast<float>(i) / static_cast<float>(count - 1);
		const float half = (kPredictionStartSize + (kPredictionEndSize - kPredictionStartSize) * t) * 0.5f;
		const int alpha = kPredictionStartAlpha + static_cast<int>((kPredictionEndAlpha - kPredictionStartAlpha) * t);
		const unsigned int color = kPredictionColor | static_cast<unsigned int>(alpha);   // 色 + 濃さ

		const Vector2 s = camera.WorldToScreen(dots[i]);
		const int left = static_cast<int>(s.x - half + 0.5f);
		const int right = static_cast<int>(s.x + half + 0.5f);
		const int top = static_cast<int>(s.y - half + 0.5f);
		const int bottom = static_cast<int>(s.y + half + 0.5f);

		Novice::DrawQuad(left, top, right, top, left, bottom, right, bottom,
			0, 0, kPredictionImageSize, kPredictionImageSize, graphHandle, color);
	}
}

// ムカデの1節を描画する。画像は横に 頭・体・しっぽ の順で並んだスプライトシート(1コマ 64x64、真上向き)
static void DrawCentipedeSegment(const Camera& camera, const CentipedeSegmentDraw& segment, int graphHandle, unsigned int color, float scale = 1.0f)
{
	const int frameSize = static_cast<int>(EnemyCentipede::kSegmentSize);
	const int srcX = frameSize * static_cast<int>(segment.type);   // 頭: 0 / 体: 64 / しっぽ: 128

	const float half = EnemyCentipede::kSegmentSize * 0.5f * scale;   // scale: 描く大きさだけを変える
	const float c = cosf(segment.angle) * half;
	const float s = sinf(segment.angle) * half;
	const Vector2 center = segment.center;

	// 画像の四隅(左上・右上・左下・右下)を、中心のまわりに回す
	const Vector2 leftTop = camera.WorldToScreen({ center.x - c - s, center.y - s + c });
	const Vector2 rightTop = camera.WorldToScreen({ center.x + c - s, center.y + s + c });
	const Vector2 leftBottom = camera.WorldToScreen({ center.x - c + s, center.y - s - c });
	const Vector2 rightBottom = camera.WorldToScreen({ center.x + c + s, center.y + s - c });

	Novice::DrawQuad(
		static_cast<int>(leftTop.x), static_cast<int>(leftTop.y),
		static_cast<int>(rightTop.x), static_cast<int>(rightTop.y),
		static_cast<int>(leftBottom.x), static_cast<int>(leftBottom.y),
		static_cast<int>(rightBottom.x), static_cast<int>(rightBottom.y),
		srcX, 0, frameSize, frameSize, graphHandle, color);
}

// ---- クリア・ゲームオーバー演出の設定(フレーム数は 60 = 1秒) ----
// 戦闘の段階。ステージの場面の中で、演出 → 結果メニューと進む
enum class BattlePhase {
	Playing,      // 通常の戦闘
	ClearWait,    // クリア: 敵を倒した。ブーメランが戻り、プレイヤーが地面に着くのを待つ
	ClearShrink,  // クリア: 敵が小さくなって消える
	ClearZoom,    // クリア: プレイヤーが手を挙げ、カメラが寄り、暗くなり、文字とメニューが出る

	DeadZoom,     // ゲームオーバー: カメラが寄って、画面が暗くなる
	DeadImage,    // ゲームオーバー: 画像とメニューが出る
	PAUSESCENE,    // ポーズ画面: 暗くなり、文字とメニューが出る
};

// クリア
constexpr int kClearWaitMinFrames = 30;       // 敵を倒してから、最低でもこれだけ待つ
constexpr int kClearWaitMaxFrames = 240;      // ブーメランが戻らなくても、これだけ待ったら次へ
constexpr int kClearShrinkFrames = 60;        // 敵が縮んで消えるまで
constexpr int kClearZoomFrames = 90;          // カメラが寄るまで
constexpr float kClearZoom = 1.8f;            // 寄ったときの拡大率
constexpr int kClearDarkFrames = 120;         // 画面が暗くなりきるまで
constexpr int kClearOverlayMaxAlpha = 200;    // 暗さの最大(0〜255。255 で真っ黒。180 で約70%)
constexpr int kClearTextDelay = 70;           // 手を挙げてから「ステージクリア」の文字が出るまで
constexpr int kClearTextDropFrames = 50;      // 文字が落ちて弾んで止まるまで
constexpr float kClearTextStartY = -140.0f;   // 文字の落ち始めの高さ(画面の上の外)
constexpr float kClearTextRestY = 140.0f;     // 文字が止まる高さ
constexpr int kStageClearImageWidth = 1210;   // 「ステージクリア」の画像の横幅
constexpr int kClearMenuDelay = 140;          // 手を挙げてからメニューが出るまで
constexpr int kClearMenuY = 560;              // メニューの縦の位置(プレイヤーに重ならないよう、左右のどちらかへ寄せる)
constexpr int kClearMenuSideMargin = 120;     // メニューを画面の横の端から離す距離
// ゲームオーバー
constexpr int kDeadZoomFrames = 100;          // カメラが寄って、画面が真っ暗になるまで
constexpr float kDeadZoom = 2.0f;             // 寄ったときの拡大率
constexpr int kDeadFadeStart = 20;            // 暗くなり始めるフレーム
constexpr int kDeadImageFadeFrames = 45;      // 画像が黒から浮かぶまで
constexpr int kDeadMenuDelay = 70;            // 画像が出始めてから、メニューが出るまで
constexpr int kDeadMenuY = 640;               // メニューの縦の位置(横は画面の中央)
// 共通
constexpr int kMenuFadeFrames = 30;           // メニューがふわっと出るまで

static float Clamp01(float t)
{
	if (t < 0.0f) { return 0.0f; }
	if (t > 1.0f) { return 1.0f; }
	return t;
}

// 最初は速く、最後はゆっくり
static float EaseOut(float t)
{
	return 1.0f - (1.0f - t) * (1.0f - t);
}

// 落ちて、弾んで、止まる(0 → 1)
static float EaseOutBounce(float t)
{
	const float n1 = 7.5625f;
	const float d1 = 2.75f;
	if (t < 1.0f / d1) { return n1 * t * t; }
	if (t < 2.0f / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
	if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
	t -= 2.625f / d1;
	return n1 * t * t + 0.984375f;
}

// ---- シーン ----
enum SceneType {
	SCENE_TITLE,         // タイトル
	SCENE_STAGE_SELECT,  // ステージ選択(左から 人型 → 雲 → ムカデのような敵)
	SCENE_STAGE1,        // 1ステージ目: 人型の敵
	SCENE_STAGE2,        // 2ステージ目: 雲の敵
	SCENE_STAGE3,        // 3ステージ目: ムカデのような敵
	SCENE_GAME_CLEAR,    // ゲームクリア
	SCENE_GAME_OVER,     // ゲームオーバー
	SCENE_GAME_SETTING,     // ゲームの設定画面
	SCENE_GAME_PAUSE,     // ゲームのポーズ画面
};

// ステージ選択で出すデバッグ表示用の名前
static const char* const kStageNames[3] = {
	"Stage1: Humanoid",
	"Stage2: Cloud",
	"Stage3: Centipede",
};

// メニュー(タイトル・ステージ選択・ゲームクリア・ゲームオーバー)の入力
struct MenuInput {
	bool confirm = false;   // 決定を押した瞬間(キーボード: SPACE / パッド: A)
	int moveX = 0;          // 選択の左右の移動(-1: 左 / +1: 右 / 0: なし)。キーボード: A・D / パッド: Lスティック
	int moveY = 0;          // 選択の上下の移動(-1: 上 / +1: 下 / 0: なし)。キーボード: W・S / パッド: Lスティック
};

// スティックの値(-32768〜32767)を、-1 / 0 / +1 にする
static int StickDirection(int value)
{
	constexpr int kStickThreshold = 16000;   // これ以上倒したら「倒している」とみなす
	if (value < -kStickThreshold) { return -1; }
	if (value > kStickThreshold) { return 1; }
	return 0;
}

// メニューの入力を読む。毎フレーム呼ぶ(スティックを倒した「瞬間」を調べるため)
//   prevStickX / prevStickY: 前のフレームのスティックの向き(この関数が更新する)
//   setDevice: true のとき、使った方(キーボード / パッド)を、ゲーム中の操作デバイスにする
static MenuInput ReadMenuInput(const char* keys, const char* preKeys, int& prevStickX, int& prevStickY, bool setDevice)
{
	MenuInput input;
	bool usedKeyboard = false;
	bool usedPad = false;

	// キーボード: SPACE で決定。A・D・W・S で選択
	if (keys[DIK_SPACE] && !preKeys[DIK_SPACE]) { input.confirm = true; usedKeyboard = true; }
	if (keys[DIK_A] && !preKeys[DIK_A]) { input.moveX = -1; usedKeyboard = true; }
	if (keys[DIK_D] && !preKeys[DIK_D]) { input.moveX = 1; usedKeyboard = true; }
	if (keys[DIK_W] && !preKeys[DIK_W]) { input.moveY = -1; usedKeyboard = true; }
	if (keys[DIK_S] && !preKeys[DIK_S]) { input.moveY = 1; usedKeyboard = true; }

	// パッド: A で決定。Lスティックで選択(倒した瞬間だけ反応する)。メニューでは操作デバイスに関係なく読む
	if (Novice::IsTriggerButton(0, kPadButton10)) { input.confirm = true; usedPad = true; }
	if (Novice::IsTriggerButton(0, kPadButton11)) { input.confirm = false; usedPad = true; }
	if (Novice::IsTriggerButton(0, kPadButton9)) { input.confirm = false; usedPad = true; }

	int lx = 0;
	int ly = 0;
	Novice::GetAnalogInputLeft(0, &lx, &ly);
	const int stickX = StickDirection(lx);
	const int stickY = StickDirection(ly);   // スティックは上が負なので、そのまま「-1: 上」になる
	if (stickX != 0 && stickX != prevStickX) { input.moveX = stickX; usedPad = true; }
	if (stickY != 0 && stickY != prevStickY) { input.moveY = stickY; usedPad = true; }
	prevStickX = stickX;
	prevStickY = stickY;

	// 使った方を、ゲーム中の操作デバイスにする(両方使ったときはパッド)
	if (setDevice) {
		if (usedKeyboard) { InputDevice::SetUsePad(false); }
		if (usedPad) { InputDevice::SetUsePad(true); }
	}
	return input;
}

Camera* camera;
Player* player;
Weapon* weapon;
UIs* UI;

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, kWindowWidth, kWindowHeight);

	Random::Init();

#pragma region リソース読み込み
	const int whiteTexture = Novice::LoadTexture("./NoviceResources/white1x1.png");//白Box

	// 回復アイテム
	const int dropHealTexture = Novice::LoadTexture("./Resources/Images/Player/cake.png");// 回復アイテム

	//看板
	const int dashSignboardTexture = Novice::LoadTexture("./Resources/Images/Signboard/DashSignboard.png");// ダッシュ看板
	const int jumpSignboardTexture = Novice::LoadTexture("./Resources/Images/Signboard/JumpSignboard.png");// ジャンプ看板

	// プレイヤー
	const int playerIdleTexture = Novice::LoadTexture("./Resources/Images/Player/Player_idle.png");	// プレイヤーの通常
	const int playerRunTexture = Novice::LoadTexture("./Resources/Images/Player/Player_Run.png");	// プレイヤーの移動
	const int playerJumpTexture = Novice::LoadTexture("./Resources/Images/Player/Player_Jump.png");	// プレイヤーのジャンプ
	const int playerAttackTexture = Novice::LoadTexture("./Resources/Images/Player/Player_throw.png");	// プレイヤーの攻撃
	const int playerGameOverTexture = Novice::LoadTexture("./Resources/Images/Player/TD1_Player_GameOver.png");	// プレイヤーのゲームオーバー

	// ブーメラン
	const int predictionTexture = Novice::LoadTexture("./Resources/Images/UI/weaponPrediction.png");   // 予測線の点(8x8)
	const int weaponNomalTexture = Novice::LoadTexture("./Resources/Images/Player/BoltBoomerang.png");	// ブーメランの通常
	const int weaponElectricTexture = Novice::LoadTexture("./Resources/Images/Player/E_BoltBoomerang.png"); // ブーメランの帯電

	// 敵１
	const int enemySparkTexture = Novice::LoadTexture("./Resources/Images/Enemy/Boss1.png");   // 敵１（人型）
	const int enemyStaffTexture = Novice::LoadTexture("./Resources/Images/Enemy/Boss1Lod.png");   // 敵１の杖(32x128。先端が上向き)
	const int enemyBulletTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss1_Bullet.png");   // 敵１の単発弾
	const int enemyBeamNodeTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss1_BeamNode.png");   // 敵１のビームの起点
	const int enemyBeamTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss1_Beam.png");   // 敵１のビーム
	const int enemyHomingBulletTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss1_HomingBullet.png");   // 敵１の誘導弾

	// 敵２
	const int enemyCloudTexture = Novice::LoadTexture("./Resources/Images/Enemy/Boss2.png");   // 敵２（雷雲）
	const int enemyCloudThunderTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss2_Thunder.png");   // 敵２（落雷）
	const int enemyCloudBulletTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss2_Bullet.png");   // 敵２ の単発弾
	const int enemyCloudBallBulletTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss2_ballBullet.png");   // 敵２ のボール

	// 敵３
	const int enemyCentipedeTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss3.png");   // 敵３の頭・体・しっぽ
	const int enemyCentipedeMinionTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss3_Mob.png");   // 敵３の雑魚敵
	const int enemyCentipedeBulletTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss3_Beam.png");   // 敵３の単発弾
	const int enemyCentipedeBigBeamTexture = Novice::LoadTexture("./Resources/Images/Enemy/TD1_Boss3_BigBeam.png");// 敵３の広範囲ビーム

	// 背景
	const int titleBackground = Novice::LoadTexture("./Resources/Images/Scene/titleBackgroundTile.png");// タイトル画面背景
	const int titleLogoTexture = Novice::LoadTexture("./Resources/Images/Scene/titleLogo.png");			// タイトルロゴ
	const int generatorTexture = Novice::LoadTexture("./Resources/Images/Scene/generator.png");			// タイトルで使う発電機
	const int titleMenuTexture = Novice::LoadTexture("./Resources/Images/UI/titleMenu.png");			// タイトル画面のメニュー
	const int boss1Background = Novice::LoadTexture("./Resources/Images/Scene/Boss1Background.png");	// 敵１の背景
	const int boss2Background = Novice::LoadTexture("./Resources/Images/Scene/Boss2Background.png");	// 敵２の背景
	const int boss3Background = Novice::LoadTexture("./Resources/Images/Scene/Boss3Background.png");	// 敵３の背景
	const int stageSelectBackground = Novice::LoadTexture("./Resources/Images/Scene/titleBackground.png");	// ステージ選択のUI
	const int stageSelectTexture = Novice::LoadTexture("./Resources/Images/Scene/StageSelect/TD1_StageSelect.png");	// ステージ選択のUI
	int stageSelectArrow = Novice::LoadTexture("./Resources/Images/Scene/StageSelect/TD1_StageSelectArrow.png");	// ステージ選択の矢印
	const int gameOverBackground = Novice::LoadTexture("./Resources/Images/Scene/gameOver.png");		// ゲームオーバー画面の背景
	const int stageClearTexture = Novice::LoadTexture("./Resources/Images/Scene/stageClear.png");		// 「ステージクリア」の文字
	const int resultMenuTexture = Novice::LoadTexture("./Resources/Images/UI/gameMenu.png");			// 結果メニュー
	const int settingTexture = Novice::LoadTexture("./Resources/Images/UI/Settings.png");			// 設定メニュー
	const int returnTitleTexture = Novice::LoadTexture("./Resources/Images/UI/returnTitle.png");			// セレクト画面のボタンでタイトルに戻る
	const int pauseSceneBottanTexture = Novice::LoadTexture("./Resources/Images/UI/PauseBottan.png");			// 戦闘画面のボタンでポーズ
	const int pauseMenuTexture = Novice::LoadTexture("./Resources/Images/UI/pouseMenu-Sheet.png");			// ポーズメニュー

	// エフェクト
	const int thunderEffectTexture	= Novice::LoadTexture("./Resources/Images/Effect/thunder.png");			// 雷のエフェクト
	const int titleLightTexture		= Novice::LoadTexture("./Resources/Images/Effect/blurredCircle.png");	// タイトルの光(512x512。白で、中心が不透明・外側が透明)
	const int particleTexture		= Novice::LoadTexture("./Resources/Images/Effect/particle.png");		// パーティクル
	const int crossTexture			= Novice::LoadTexture("./Resources/Images/Effect/cross.png");			// 十字

	// 【仮】発電機の画像(56x128)ができたら、下の2行を LoadTexture に差し替える(TitleEffect::Init の最後の数字も 64 にする)
	const int titlePlugTexture = generatorTexture;
	const int kTitlePlugImageWidth = 56;
	const int kTitlePlugImageHeight = 128;
	// 【仮】タイトルのメニュー画像(PLAY GAME / EXIT GAME の「選んでいる絵」を横に2枚並べたもの)ができたら差し替える。大きさは下の定数に合わせる
	//const int titleMenuTexture = resultMenuTexture;
	const int kTitleMenuFrameWidth = 512;    // メニュー画像の1枚の大きさ
	const int kTitleMenuFrameHeight = 384;
	const int kTitleMenuY = 640;             // メニューを描く高さ(画面の上から)


#pragma endregion

#pragma region Sounds

	Sound sound;
	sound.Load();

	Cooldown winLossStartSETimer{ 60 }; // どちらかのHPが0になってからSEを再生するまでの遅延
	bool isWinLossSEPending = false;    // 再生待ちフラグ
	SE pendingWinLossSE = SE::StageClear; // 鳴らすSEの種類

#pragma endregion

#pragma region エフェクト

	// メンバ変数やローカル変数でインスタンスを用意
	Effect effect;
	effect.Initialize();

	// 回復エフェクト
	RisingParticleParams healParams;
	healParams.graphHandle = crossTexture;
	healParams.texWidth = 16;
	healParams.texHeight = 16;
	healParams.spawnPerSecond = 10.0f;
	healParams.rangeX = 32.0f;       // キャラの横幅に合わせて発生
	healParams.rangeY = 32.0f;
	healParams.minSpeedY = 1.0f;     // ゆっくり上昇
	healParams.maxSpeedY = 2.5f;
	healParams.minScale = 0.5f;
	healParams.maxScale = 1.0f;
	healParams.color = 0x55FF88FF;   // 明るい緑

	// 武器の帯電エフェクト
	AnimatedParticleParams thunderParams;
	thunderParams.graphHandle = thunderEffectTexture;
	thunderParams.texWidth = 40;
	thunderParams.texHeight = 40;
	thunderParams.frameCount = 4;
	thunderParams.frameDuration = 2;      // 2Fごとに切り替わり、計8Fで消える
	thunderParams.spawnPerSecond = 60.0f; // 1秒間に発生させる回数
	thunderParams.rangeX = 24.0f;         // 武器のサイズに合わせる
	thunderParams.rangeY = 24.0f;
	thunderParams.minAngle = 0.0f;        // 向きをランダムにして毎回違う形の雷に見せる
	thunderParams.maxAngle = 6.283185f;
	thunderParams.minScale = 0.6f;
	thunderParams.maxScale = 1.0f;
	thunderParams.color = WHITE;

#pragma endregion

	// ---- シーン ----
	SceneType scene = SCENE_TITLE;
	SceneType beforeScene = SCENE_TITLE;
	int selectedStage = 0;   // ステージ選択で選んでいるステージ(0: 人型 / 1: 雲 / 2: ムカデ)
	int prevStickX = 0;      // 前のフレームの、Lスティックの向き(メニュー用)
	int prevStickY = 0;

	// ---- 戦闘で使うもの(ステージを始めるたびに作り直す) ----
	EnemyCloud* enemycloud = nullptr;
	EnemySpark* enemyspark = nullptr;
	EnemyCentipede* enemycentipede = nullptr;
	// camera と player はグローバル変数(最初から nullptr)。startStage で作る


	// どの敵が出ているか(ステージごとに、ステージを始めるときに決まる)
	bool enableCloud = false;
	bool enableSpark = false;
	bool enableCentipede = false;

	const int kCentipedeBodyCount = 10;	// ムカデの体の節の数(頭としっぽは含まない)

	Cooldown playerInvincible{ 60 };	// プレイヤーの被弾後の無敵時間(フレーム)
	const int kWeaponDamage = 2;
	const float kReturnDamageMultiplier = 1.2f;	// ブーメランの復路のダメージ倍率
	const float kContactDamage = 2.0f;
	float kWorldOriginY = 896.0f; // 従来の「ワールドのY=0が画面のどこか」(画面の見た目を変えないために使う)

#pragma region 敵の攻撃力

	// ----EnemySpark----
	const float kBoss1ShotDamage = 4.0f;//単発弾のダメージ
	//const float kBoss1BeamDamage = 5.0f;// これはEnemySpark.hで書いてある
	const float kBoss1HomingDamage = 5.0f;//誘導弾のダメージ

	// ----EnemyCloud----
	const float kBoss2ShotDamage = 8.0f;//単発弾のダメージ
	const float kBoss2OrbitDamage = 8.0f;//ボールのダメージ
	const float kBoss2ThunderDamage = 10.0f;//落雷のダメージ

	// ----EnemyCentipede----
	const float kBoss3DashDamage = 15.0f;//ムカデの突進のダメージ
	//const float kBoss3BigBeamDamage = 8.0f; デカビームのダメージ。これはEnemyCentipede.hで書いてある
	const float kBoss3SummonDamage = 10.0f;//ムカデの雑魚敵のダメージ
	const float kBoss3BeamDamage = 10.0f;//ムカデの単発弾のダメージ

#pragma endregion

	//bool isPadAttackTrigger = false; //パッドで攻撃したか

	// カメラ: 今までと同じ見た目(Y=0が画面の800px)になるよう、カメラ中心のYを決める
	const float kCameraY = kWorldOriginY - kWindowHeight * 0.5f;

	camera = new Camera(
		Vector2(kWindowWidth * 0.5f, kCameraY),
		Vector2(static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)),
		kWorldWidth,
		kCameraY,            // minY: 今の見た目(地面が画面の800px)より下には行かない
		kCameraY + 1000.0f); // maxY: 上方向にどこまでスクロールするか

	player = new Player(Vector2(640.0f, 64.0f), Vector2(5.0f, 5.0f), Vector2(64.0f, 64.0f), 100.0f, camera,
		Novice::LoadTexture("./NoviceResources/white1x1.png"));

	UI = new UIs(Vector2(1400.0f, 960.0f), Vector2(128.0f, 64.0f));
	// 回復(数値はここで調整)
	const int kRegenFrames = 300;         // リジェネ1個分の持続時間(フレーム。300 = 5秒)
	const int kRegenTickInterval = 60;    // 何フレームに一回回復するか(60 = 1秒に一回)
	const float kRegenTickAmount = 1.0f;  // 一回の回復量(1個分の合計 = 回復する回数 × この値)
	const int kDropChance = 10;           // 攻撃を当てたときにドロップする確率(%)

	//HealFlask flask(kFlaskCooldown, kFlaskAmount);
	RegenEffect regen(kRegenFrames, kRegenTickInterval, kRegenTickAmount);
	std::vector<HealDrop> drops;

	// ----背景----
	Vector2 backgroundPos{};
	Vector2 backgroundDrawPos{};
	// 背景画像のサイズと基準位置
	const float kBgWidth = 1920.0f;
	const float kBgHeight = 1400.0f;


	Vector2 mouseDirection = {};

	int frameCount = 0;
	int FPS = 60;

	// 人型の敵のビームに当たっていて動けない間は true(前のフレームの結果を、今フレームの入力に使う)
	bool playerHeld = false;
	// ブーメランの「往路・復路」ごとに変わる番号(誘導弾が、同じ往路・復路で2回ダメージを受けないようにする)
	int boomerangPhaseId = 0;
	bool prevFlying = false;
	bool prevReturning = false;
	// キー入力結果を受け取る箱
	char keys[256] = { 0 };
	char preKeys[256] = { 0 };

	// ---- クリア・ゲームオーバーの演出 ----
	BattlePhase battlePhase = BattlePhase::Playing;
	int phaseTimer = 0;            // いまの段階に入ってからの経過フレーム
	float cameraZoom = 1.0f;       // カメラの拡大率
	bool isMenuOnLeft = false;     // クリアのメニューを左に出すか(プレイヤーのいない側に出す)
	bool isExitRequested = false;  // EXIT GAME が選ばれた
	ResultMenu resultMenu;
	resultMenu.Init(resultMenuTexture, &sound);

	// ---- タイトル ----
	TitleEffect titleEffect;   // 暗い部屋・発電機・ロゴの点灯・雷。「ロゴが光ったか」もここで覚えている
	titleEffect.Init(titleLogoTexture, thunderEffectTexture, titleLightTexture, titlePlugTexture, kTitlePlugImageWidth, kTitlePlugImageHeight);
	TitleMenu titleMenu;
	titleMenu.Init(titleMenuTexture, kTitleMenuFrameWidth, kTitleMenuFrameHeight, &sound);
	bool prevTitleMenuReady = false;   // 前のフレームで、メニューが出ていたか

	PauseScenes pauseScenes;
	pauseScenes.Init(pauseMenuTexture, &sound);

	const int kTitleChargedFrames = 1000000000;              // タイトルでの帯電の長さ(切れないように、とても長くする)

	// ステージを始める準備(stage: 0 = 1ステージ目 / 1 = 2ステージ目 / 2 = 3ステージ目)
	// 前の戦闘のものを全部作り直すので、何度戦っても、毎回同じ状態から始まる
	auto startStage = [&](int stage) {
		delete enemycloud;
		delete enemyspark;
		delete enemycentipede;
		delete weapon;
		delete player;
		delete camera;

		//camera = new Camera(
		//	Vector2(kWindowWidth * 0.5f, kCameraY),
		//	Vector2(static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)),
		//	kWorldWidth,
		//	kCameraY,            // minY: 今の見た目(地面が画面の800px)より下には行かない
		//	kCameraY + 1000.0f); // maxY: 上方向にどこまでスクロールするか

		//player = new Player(Vector2(640.0f, 64.0f), Vector2(5.0f, 5.0f), Vector2(64.0f, 64.0f), 100.0f, camera, whiteTexture);

		// startStage 内の camera 生成時
		camera = new Camera(
			Vector2(kWindowWidth * 0.5f, kCameraY),
			Vector2(static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)),
			kWorldWidth,
			kCameraY,
			kCameraY + (kBgHeight - kWindowHeight)); // 1400 - 1080 = 320.0f まで上スクロール可能

		player = new Player(Vector2(640.0f, 64.0f), Vector2(5.0f, 5.0f), Vector2(64.0f, 64.0f), 100.0f, camera, whiteTexture);

		weapon = new Weapon(Vector2(640.0f, 25.0f), Vector2(29.0f, 48.0f), Vector2(5.0f, 5.0f), weaponNomalTexture);
		weapon->SetSound(&sound);

		// 雲の敵
		enemycloud = new EnemyCloud(Vector2(1200.0f, 640.0f), Vector2(512.0f, 256.0f), Vector2(0.0f, 0.0f), 200.0f, whiteTexture);
		enemycloud->SetSound(&sound);

		// 人型の敵(雲より弱い)。左上の座標・大きさ 128x128・HP 100
		enemyspark = new EnemySpark(Vector2(900.0f, 420.0f), Vector2(128.0f, 128.0f), Vector2(0.0f, 0.0f), 100.0f, whiteTexture);
		enemyspark->SetSound(&sound);

		// ムカデの敵。頭の左上の座標・HP 150・体の節の数
		enemycentipede = new EnemyCentipede(Vector2(1500.0f, 520.0f), 150.0f, enemyCentipedeTexture, kCentipedeBodyCount);
		enemycentipede->SetSound(&sound);

		// ステージごとに出る敵: 1ステージ目 = 人型 / 2ステージ目 = 雲 / 3ステージ目 = ムカデ
		enableSpark = (stage == 0);
		enableCloud = (stage == 1);
		enableCentipede = (stage == 2);

		playerInvincible = Cooldown{ 60 };
		//flask = HealFlask(kFlaskCooldown, kFlaskAmount);
		regen = RegenEffect(kRegenFrames, kRegenTickInterval, kRegenTickAmount);
		drops.clear();

		mouseDirection = Vector2{};
		playerHeld = false;
		boomerangPhaseId = 0;
		prevFlying = false;
		prevReturning = false;

		// 演出も最初から
		battlePhase = BattlePhase::Playing;
		phaseTimer = 0;
		cameraZoom = 1.0f;
		resultMenu.Reset();

		};



	// タイトルを始める準備。プレイヤー・ブーメラン・カメラを作り直す(戦闘の敵には触らない)
	// keepLogoLit: true のとき、ロゴは光ったまま(クレジット・チュートリアル・設定などから戻ったとき)
	auto startTitle = [&](bool keepLogoLit) {
		delete weapon;
		delete player;
		delete camera;

		camera = new Camera(
			Vector2(kWindowWidth * 0.5f, kCameraY),
			Vector2(static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)),
			kWorldWidth,
			kCameraY,
			kCameraY + (kBgHeight - kWindowHeight));

		player = new Player(Vector2(640.0f, 64.0f), Vector2(5.0f, 5.0f), Vector2(64.0f, 64.0f), 100.0f, camera, whiteTexture);
		weapon = new Weapon(Vector2(640.0f, 25.0f), Vector2(29.0f, 48.0f), Vector2(5.0f, 5.0f), weaponNomalTexture);

		// タイトルには電気ゲージがない: 発電機に1回当たればすぐ帯電して、そのまま切れない
		weapon->electric.gaugeMax = 1.0f;
		weapon->electric.chargePerHit = 1.0f;
		weapon->electric.hitIntervalFrames = 1;
		weapon->electric.chargedFrames = kTitleChargedFrames;

		mouseDirection = Vector2{};
		boomerangPhaseId = 0;
		prevFlying = false;
		prevReturning = false;

		titleEffect.Reset(keepLogoLit);
		titleMenu.Reset();
		prevTitleMenuReady = false;
		};

	// タイトルから行って、戻ってきたときにロゴを光らせたままにする場面(クレジット・チュートリアル・設定など)
	// そういう場面を SceneType に足したら、ここに足す。ゲームの場面(ステージ・クリア・ゲームオーバー)から戻ったときは、ロゴは消える
	auto isTitleSubScene = [](SceneType s) {
		(void)s;
		return false;
		};

	startTitle(false);   // 最初の場面はタイトル

	/*float halfWidth = weapon->Size().x / 2.0f;
	float halfHeight = weapon->Size().y / 2.0f;
	Vector2 leftTop = { -halfWidth, -halfHeight };
	Vector2 rightTop = { halfWidth, -halfHeight };
	Vector2 leftBottom = { -halfWidth, halfHeight };
	Vector2 rightBottom = { halfWidth, halfHeight };*/


	/*int controllerPushUIGraphHandle = Novice::LoadTexture("./");
	int controllerOffUIGraphHandle = Novice::LoadTexture("./Resources/Images/UI/ControllerOffUI.png");
	int controllerOnUIGraphHandle = Novice::LoadTexture("./Resources/Images/UI/ControllerOnUI.png");*/

	float damagedTimer = 0;//ダメージ当たった瞬間に0にする
	float UIsDamage = 0;//ダメージ回収変数




	Vector2 kScreenMax = { 1920.0f,1080.0f };
	Vector2 kScreenMin = { 0.0f,0.0f };
	// ウィンドウの×ボタンが押されるまでループ
	while (Novice::ProcessMessage() == 0) {
		// フレームの開始
		Novice::BeginFrame();

		// キー入力を受け取る
		memcpy(preKeys, keys, 256);
		Novice::GetHitKeyStateAll(keys);

		// 操作デバイスの切り替え(デバッグ用): K キー。K はどちらのデバイスの操作中でも効く
		// ふだんは、メニューで SPACE / A を押した方に自動で切り替わる(ReadMenuInput)
		if (keys[DIK_K] && !preKeys[DIK_K]) {
			InputDevice::Toggle();
		}

		// ゲーム操作用のキー入力。パッド操作中は全部 0 になる(ゲームの処理にはこちらを渡す)
		char inputKeys[256];
		char inputPreKeys[256];
		InputDevice::FilterKeys(keys, inputKeys);
		InputDevice::FilterKeys(preKeys, inputPreKeys);

		// メニュー(タイトル・ステージ選択・ゲームクリア・ゲームオーバー)の入力。毎フレーム読む
		const bool isMenuScene = (scene == SCENE_GAME_SETTING);
		MenuInput menu = ReadMenuInput(keys, preKeys, prevStickX, prevStickY, isMenuScene);

		SceneType nextScene = scene;   // シーンの切り替えは、このフレームの処理が終わってから行う
		ResultMenu::Action menuResultAction = ResultMenu::Action::None;   // 結果メニューで選ばれたもの(このフレームの処理が終わってから実行する)
		PauseScenes::Action menuPauseAction = PauseScenes::Action::None;   // ポーズ画面メニューで選ばれたもの(このフレームの処理が終わってから実行する)

		switch (scene) {
		case SCENE_TITLE: {
			// 必要なものが作られているか確認する(startTitle で作る。万一ないときは作り直す)
			if (camera == nullptr || player == nullptr || weapon == nullptr) {
				startTitle(false);
			}

			///
			/// 更新処理
			///

			// フレームカウント(アニメーション用)
			if (frameCount >= 0 && frameCount <= FPS) {
				frameCount++;
				if (frameCount == FPS) {
					frameCount = 0;
				}
			}

			titleEffect.Update();

			// メニューが出た瞬間に、メニューを最初の状態に戻す
			const bool menuReady = titleEffect.IsMenuReady();
			if (menuReady && !prevTitleMenuReady) {
				titleMenu.Reset();
			}
			prevTitleMenuReady = menuReady;

#pragma region 戦闘シーンと同じようにプレイヤーを動かす

			float preJumpCount = player->JumpCount();

			// メニューが出ている間は、プレイヤーを止める(ジャンプ・移動・投げる)
			if (!menuReady) {
				// ジャンプ
				player->Jump(inputKeys, inputPreKeys, *player->Velocity());
				// 移動
				player->Move(inputKeys, inputPreKeys, *player->Velocity(), pad);
			}

			pad->Input();

			// ジャンプカウントが増えたら鳴らす
			if (player->JumpCount() > preJumpCount) {
				sound.PlaySE(SE::Jump, 0.08f);
			}

			// 重力は常にかかる(攻撃中も、空中にいれば落ちる)
			player->UpdateGravity();

			// ジャンプカウントが0（地面にいる）なら鳴らす
			if (player->JumpCount() == 0 && preJumpCount > 0) {
				sound.PlaySE(SE::LandingJump);
			}

			// タイトルは画面の中だけ動ける
			player->ClampX(0.0f, kBgWidth);

			// 攻撃ボタンを押した瞬間にブーメランを投げる状態になる
			if (!menuReady) {
				player->UpdateAttack(mouseDirection);
			}

			// ブーメラン: 投げる → 飛行の更新 → キャッチ
			const Vector2 playerCenterNow{
				player->Pos().x + player->Size().x * 0.5f,
				player->Pos().y - player->Size().y * 0.5f
			};
			// 投げる処理
			if (player->isSingleAttack() && !weapon->IsFlying()) {
				weapon->Throw(playerCenterNow, mouseDirection, player->isRight());
			}
			if (weapon->UpdateBoomerang(playerCenterNow)) {
				player->SetSingleAttack(false);   // キャッチ → 次の攻撃が可能に
				sound.StopSE(SE::Boomerang);
			}

			// 往路・復路が切り替わるたび(投げた瞬間も)に番号を進める
			if ((weapon->IsFlying() && !prevFlying) || (weapon->IsReturning() && !prevReturning)) {
				++boomerangPhaseId;
				if (weapon->IsFlying()) {
					sound.PlaySE(SE::Boomerang, 0.2f, true);
				}
			}
			prevFlying = weapon->IsFlying();
			prevReturning = weapon->IsReturning();

			rotateTheta += 0.4f;   // ブーメランの回転

#pragma endregion

#pragma region 発電機・ロゴとの当たり判定

			bool isTitleLightUp = false;

			if (weapon->IsFlying()) {
				const Rect weaponRect = MakeRect(weapon->Pos(), weapon->Size());

				// ブーメランが発電機に当たったら、帯電する
				if (IsHit(weaponRect, titleEffect.PlugRect())) {
					if (weapon->AddElectric()) {
						sound.PlaySE(SE::WeaponElectric);   // ← 帯電の音を Sound に足したら、ここで鳴らす
					}
				}

				// 帯電したブーメランがロゴに当たったら、ロゴが光る(光ったあとは、そのまま)
				if (!titleEffect.IsLit() && weapon->IsCharged() && IsHit(weaponRect, titleEffect.LogoRect())) {
					titleEffect.LightUp();
					isTitleLightUp = true;
					sound.PlaySE(SE::WeaponCharge);   // ← ロゴが光る音を Sound に足したら、ここで鳴らす
				}
			}

			if (isTitleLightUp) {
				sound.PlayBGM(BGM::Title);
			}

#pragma endregion

			// メニュー(光ってから数秒後に出る)。操作は結果メニューと同じ
			if (menuReady) {
				const TitleMenu::Action titleAction = titleMenu.Update(menu.moveY, menu.confirm);
				TitleMenu::Action preTitleAction = titleAction;

				if (titleAction == TitleMenu::Action::PlayGame) {
					sound.PlaySE(SE::Decision);
					beforeScene = scene;
					nextScene = SCENE_STAGE_SELECT;
				}
				else if (titleAction == TitleMenu::Action::SETTING) {
					beforeScene = scene;
					nextScene = SCENE_GAME_SETTING;
				}
				else if (titleAction == TitleMenu::Action::Exit) {
					sound.PlaySE(SE::Decision);
					isExitRequested = true;
				}

				// 実際に選択位置が変わったときだけSEを鳴らす
				if (titleAction != preTitleAction) {
					sound.PlaySE(SE::CursorMovement); // カーソルが移動した音
				}
			}

			///
			/// 描画処理
			///

			//// 【仮】背景と地面(専用の背景ができたら差し替える)
			//Novice::DrawBox(0, 0, kWindowWidth, kWindowHeight, 0.0f, kTitleBackgroundColor, kFillModeSolid);
			//const int groundScreenY = static_cast<int>(camera->WorldToScreen(Vector2(0.0f, 0.0f)).y);
			//Novice::DrawBox(0, groundScreenY, kWindowWidth, kWindowHeight - groundScreenY, 0.0f, kTitleGroundColor, kFillModeSolid);

			// 背景
			Novice::DrawSprite(0, 0, titleBackground, 1.0f, 1.0f, 0.0f, WHITE);

			titleEffect.DrawPlug(*camera);        // 発電機
			titleEffect.DrawDarkness();           // 暗さ

			const unsigned int actorTint = titleEffect.ActorTint();

			// ダッシュ看板
			{
				Vector2 jumpSignboardPos = { 150.0f, 448.0f };
				Vector2 jumpSignboardSize = { 128.0f, 448.0f };
				Vector2 dashSignboardPos = { 300.0f, 320.0f };
				Vector2 dashSignboardSize = { 128.0f, 320.0f };
				DrawWorldBox(*camera, jumpSignboardPos, jumpSignboardSize, jumpSignboardTexture, 2, frameCount, false, actorTint);
				DrawWorldBox(*camera, dashSignboardPos, dashSignboardSize, dashSignboardTexture, 4, frameCount, false, actorTint);
			}

			// プレイヤー(暗いときは、少し暗い色で描く)
			if (player->isAttack()) {//攻撃時
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerAttackTexture, 4, player->AttackFrame(), player->isRight(), actorTint);
			}
			else if (player->isJump()) {//ジャンプ時
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerJumpTexture, 4, frameCount, player->isRight(), actorTint);
			}
			else if (!menuReady && (player->PressMove() || player->isDash())) {//移動
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerRunTexture, 4, frameCount, player->isRight(), actorTint);
			}
			else {//通常
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerIdleTexture, 4, frameCount, player->isRight(), actorTint);
			}

			// ブーメランの予測線: 手元に無い時も常に(メニューが出ている間は出さない)
			if (!menuReady) {
				Vector2 aimDirection{};
				player->CalcAimDirection(aimDirection);
				std::vector<Vector2> predictionDots;
				weapon->PredictTrajectory(playerCenterNow, aimDirection, player->isRight(), kPredictionSpacing, predictionDots);
				DrawPredictionDots(*camera, predictionDots, predictionTexture);
			}

			// 武器の描画（weapon->Pos() が左上基準の場合）
			Vector2 titleWeaponCenter = playerCenterNow;
			if (weapon->IsActive()) {
				titleWeaponCenter = {
					weapon->Pos().x + weapon->Size().x * 0.5f,
					weapon->Pos().y - weapon->Size().y * 0.5f
				};
				if (weapon->IsCharged()) {
					DrawWorldRotatedBox(*camera, titleWeaponCenter, weapon->Size(), rotateTheta, weaponElectricTexture, 2, frameCount, 0xffffffff);
				}
				else {
					DrawWorldRotatedBox(*camera, titleWeaponCenter, weapon->Size(), rotateTheta, weaponNomalTexture, 1, frameCount, actorTint);
				}
			}

			titleEffect.SetLogoLitColor(0xfff352);

			UI->Show();
			// 光(発電機・帯電したブーメラン・ロゴ)とフラッシュ
			titleEffect.DrawLights(*camera, playerCenterNow, titleWeaponCenter, weapon->IsActive(), weapon->IsCharged());
			titleEffect.DrawThunders(*camera);    // 雷(ロゴの背面)
			titleEffect.DrawLogo(*camera);        // ロゴ			

			// メニュー(いちばん手前)
			if (menuReady) {
				titleMenu.Draw((kWindowWidth - titleMenu.FrameWidth()) / 2, kTitleMenuY, titleEffect.MenuAlpha());
			}
			UI->Show();
#ifdef _DEBUG
			Novice::ScreenPrintf(0, 0, "Scene: TITLE");
			Novice::ScreenPrintf(0, 20, "Input: %s", InputDevice::UsePad() ? "PAD" : "KEYBOARD");
			Novice::ScreenPrintf(0, 40, "Logo: %s  LitFrames:%d  Charged:%d", titleEffect.IsLit() ? "LIT" : "DARK", titleEffect.LitFrames(), weapon->IsCharged() ? 1 : 0);
#endif
			break;
		}
		case SCENE_GAME_SETTING: {


			Novice::DrawSprite(0, 0, titleBackground, 1.0f, 1.0f, 0.0f, WHITE);

			if (InputDevice::UsePad()) {
				Novice::DrawQuad(
					static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMax.y),
					static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMax.y),
					static_cast<int>(0), 0,
					static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMax.y),
					settingTexture, WHITE);

			}
			else {
				Novice::DrawQuad(
					static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMax.y),
					static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMax.y),
					static_cast<int>(kScreenMax.x), 0,
					static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMax.y),
					settingTexture, WHITE);
			}

			titleEffect.DrawDarkness();           // 暗さ
			if ((keys[DIK_ESCAPE] && !preKeys[DIK_ESCAPE] || keys[DIK_SPACE] && !preKeys[DIK_SPACE]) && !InputDevice::UsePad()) {
				
				if (beforeScene == SCENE_STAGE1) {
					beforeScene = scene;
					nextScene = SCENE_STAGE1;
				}
				else if (beforeScene == SCENE_STAGE2) {
					beforeScene = scene;
					nextScene = SCENE_STAGE2;
				}
				else if (beforeScene == SCENE_STAGE3) {
					beforeScene = scene;
					nextScene = SCENE_STAGE3;
				}
				else {
					beforeScene = scene;
					nextScene = SCENE_TITLE;
				}

			}
			else if ((InputDevice::IsTriggerButton(kPadButton10)) && InputDevice::UsePad()) {
				if (beforeScene == SCENE_STAGE1) {
					beforeScene = scene;
					nextScene = SCENE_STAGE1;
				}
				else if (beforeScene == SCENE_STAGE2) {
					beforeScene = scene;
					nextScene = SCENE_STAGE2;
				}
				else if (beforeScene == SCENE_STAGE3) {
					beforeScene = scene;
					nextScene = SCENE_STAGE3;
				}
				else {
					beforeScene = scene;
					nextScene = SCENE_TITLE;
				}
			}
			menu = ReadMenuInput(keys, preKeys, prevStickX, prevStickY, isMenuScene);

			break;
		}

		case SCENE_STAGE_SELECT: {
			///
			/// 更新処理
			///

			Vector2 bottanSize = { 466.0f,64.0f };
			Vector2 drawSize = { 266.0f,64.0f };
			// 移動する前の選択番号を記憶
			int preStage = selectedStage;

			// 左右で選択(端で止まる)。左から 人型 → 雲 → ムカデ
			selectedStage += menu.moveX;
			if (selectedStage < 0) { selectedStage = 0; }
			if (selectedStage > 2) { selectedStage = 2; }

			// 実際に選択位置が変わったときだけSEを鳴らす
			if (selectedStage != preStage) {
				sound.PlaySE(SE::CursorMovement);
			}

			if (menu.confirm) {
				sound.PlaySE(SE::Decision);
				beforeScene = scene;
				nextScene = static_cast<SceneType>(SCENE_STAGE1 + selectedStage);
			}



			if ((keys[DIK_ESCAPE] && !preKeys[DIK_ESCAPE]) && !InputDevice::UsePad()) {
				beforeScene = scene;
				nextScene = SCENE_TITLE;
			}
			else if ((InputDevice::IsTriggerButton(kPadButton11)) && InputDevice::UsePad()) {
				beforeScene = scene;
				nextScene = SCENE_TITLE;
			}
			///
			/// 描画処理
			///

			Novice::DrawSprite(0, 0, stageSelectBackground, 1.0f, 1.0f, 0.0f, WHITE);
			Novice::DrawSprite(0, 0, stageSelectTexture, 1.0f, 1.0f, 0.0f, WHITE);




			if (!InputDevice::UsePad()) {
				stageSelectArrow = Novice::LoadTexture("./Resources/Images/Scene/StageSelect/TD1_StageSelectArrow.png");	// ステージ選択の矢印
				Novice::DrawQuad(
					static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(bottanSize.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(kScreenMin.x), static_cast<int>(bottanSize.y),
					static_cast<int>(bottanSize.x), static_cast<int>(bottanSize.y),
					static_cast<int>(bottanSize.x), 0,
					static_cast<int>(bottanSize.x), static_cast<int>(bottanSize.y),
					returnTitleTexture, WHITE);

			}
			else {
				stageSelectArrow = Novice::LoadTexture("./Resources/Images/Scene/StageSelect/TD1_StageSelectPad.png");	// ステージ選択の矢印
				Novice::DrawQuad(
					static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(bottanSize.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(kScreenMin.x), static_cast<int>(bottanSize.y),
					static_cast<int>(bottanSize.x), static_cast<int>(bottanSize.y),
					static_cast<int>(0), 0,
					static_cast<int>(bottanSize.x), static_cast<int>(bottanSize.y),
					returnTitleTexture, WHITE);

			}
			Novice::DrawSprite(280 + selectedStage * 500, 70, stageSelectArrow, 1.0f, 0.8f, 0.0f, WHITE);


#ifdef _DEBUG
			Novice::ScreenPrintf(0, 0, "Scene: STAGE SELECT");
			Novice::ScreenPrintf(0, 20, "Selected: %d  (%s)", selectedStage + 1, kStageNames[selectedStage]);
			Novice::ScreenPrintf(0, 40, "Input: %s", InputDevice::UsePad() ? "PAD" : "KEYBOARD");
#endif
			break;

		}

		case SCENE_STAGE1:
		case SCENE_STAGE2:
		case SCENE_STAGE3:
		{
			if (!InputDevice::UsePad()) {//キーボード時
				if (keys[DIK_ESCAPE] && !preKeys[DIK_ESCAPE] && (battlePhase != BattlePhase::PAUSESCENE )) {
					beforeScene = scene;
					battlePhase = BattlePhase::PAUSESCENE;
					pauseScenes.Reset();
				}
				
			}
			else {
				if (InputDevice::IsTriggerButton(kPadButton4) && (battlePhase != BattlePhase::PAUSESCENE )) {
					beforeScene = scene;
					battlePhase = BattlePhase::PAUSESCENE;
					pauseScenes.Reset();
				}
				
			}



			Novice::DrawBox(
				static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMin.y),
				static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMax.y),
				0.0f, 0xffffff90, kFillModeSolid
			);



			// 戦闘に必要なものが作られているか確認する(startStage で作る。万一ないときは、ステージ選択へ戻す)
			if (camera == nullptr || player == nullptr || weapon == nullptr || enemycloud == nullptr || enemyspark == nullptr || enemycentipede == nullptr) {
				nextScene = SCENE_STAGE_SELECT;
				break;
			}

			///
			/// ↓更新処理ここから
			///
		/*	ImGui::Begin("");

			ImGui::End();*/

#pragma region フレームカウントを増やす
			if (frameCount >= 0 && frameCount <= FPS) {
				frameCount++;
				if (frameCount == FPS) {
					frameCount = 0;
				}
			}
#pragma endregion

#pragma region 演出(クリア・ゲームオーバー)

			// 演出の段階を進める
			switch (battlePhase) {
			case BattlePhase::ClearWait:
				++phaseTimer;
				// ブーメランが戻って、プレイヤーが地面に着くまで待つ(戻ってこなくても、一定時間で次へ)
				if ((phaseTimer >= kClearWaitMinFrames && !weapon->IsFlying() && !player->isJump()) || phaseTimer >= kClearWaitMaxFrames) {
					battlePhase = BattlePhase::ClearShrink;
					phaseTimer = 0;
				}
				break;
			case BattlePhase::ClearShrink:
				++phaseTimer;
				if (phaseTimer >= kClearShrinkFrames) {
					battlePhase = BattlePhase::ClearZoom;
					phaseTimer = 0;
				}
				break;
			case BattlePhase::DeadZoom:
				++phaseTimer;
				if (phaseTimer >= kDeadZoomFrames) {
					battlePhase = BattlePhase::DeadImage;
					phaseTimer = 0;
				}
				break;
			case BattlePhase::ClearZoom:
			case BattlePhase::DeadImage:
				++phaseTimer;
				break;
			case BattlePhase::Playing:
				break;
			case BattlePhase::PAUSESCENE:
				break;
			}

			const bool isPlaying = (battlePhase == BattlePhase::Playing);
			const bool isClear = (battlePhase == BattlePhase::ClearWait || battlePhase == BattlePhase::ClearShrink || battlePhase == BattlePhase::ClearZoom);
			const bool isDead = (battlePhase == BattlePhase::DeadZoom || battlePhase == BattlePhase::DeadImage);
			const bool drawEnemyAttacks = !isClear;   // クリアの演出中は、敵の攻撃を全部消す(描かない・動かさない・当たらない)
			const bool allStopAction = (battlePhase == BattlePhase::PAUSESCENE);   // ポーズ中は動かさない(動かさない・当たらない)


			// 敵の大きさ(クリアで縮んで消える。最初はゆっくり、最後は速く)
			float enemyScale = 1.0f;
			if (battlePhase == BattlePhase::ClearShrink) {
				const float t = Clamp01(static_cast<float>(phaseTimer) / kClearShrinkFrames);
				enemyScale = 1.0f - t * t;
			}
			else if (battlePhase == BattlePhase::ClearZoom) {
				enemyScale = 0.0f;
			}

			// カメラの拡大率
			cameraZoom = 1.0f;
			if (battlePhase == BattlePhase::ClearZoom) {
				cameraZoom = 1.0f + (kClearZoom - 1.0f) * EaseOut(Clamp01(static_cast<float>(phaseTimer) / kClearZoomFrames));
			}
			else if (battlePhase == BattlePhase::DeadZoom) {
				cameraZoom = 1.0f + (kDeadZoom - 1.0f) * EaseOut(Clamp01(static_cast<float>(phaseTimer) / kDeadZoomFrames));
			}
			else if (battlePhase == BattlePhase::DeadImage) {
				cameraZoom = kDeadZoom;
			}

			// 結果のメニュー(クリア: 手を挙げたあと / ゲームオーバー: 画像が出たあと)
			int menuAlpha = 0;
			if (battlePhase == BattlePhase::ClearZoom || battlePhase == BattlePhase::DeadImage) {
				const int menuDelay = (battlePhase == BattlePhase::ClearZoom) ? kClearMenuDelay : kDeadMenuDelay;
				if (phaseTimer == menuDelay) {
					resultMenu.Reset();
					if (battlePhase == BattlePhase::ClearZoom) {
						// プレイヤーが画面の右にいれば左へ、左にいれば右へ出す(プレイヤーに重ならないように)
						const Vector2 playerScreen = camera->WorldToScreen(Vector2(
							player->Pos().x + player->Size().x * 0.5f,
							player->Pos().y - player->Size().y * 0.5f));
						isMenuOnLeft = (playerScreen.x >= kWindowWidth * 0.5f);
					}
				}
				if (phaseTimer >= menuDelay) {
					menuAlpha = static_cast<int>(255.0f * Clamp01(static_cast<float>(phaseTimer - menuDelay) / kMenuFadeFrames));
					menuResultAction = resultMenu.Update(menu.moveY, menu.confirm);
				}
			}

#pragma endregion

#pragma region 戦闘BGM

			if (!isPlaying) {
				// 演出中はBGMを流さない
			}
			else if (enableSpark) {
				sound.PlayBGM(BGM::Boss1);
			}
			else if (enableCloud) {
				sound.PlayBGM(BGM::Boss2);
			}
			else if (enableCentipede) {
				sound.PlayBGM(BGM::Boss3);
			}


			// 勝敗SEの遅延再生処理（1回だけ鳴らす）
			if (isWinLossSEPending) {
				winLossStartSETimer.Update();
				if (winLossStartSETimer.IsReady()) {
					sound.PlaySE(pendingWinLossSE);
					isWinLossSEPending = false; // フラグを折って2回目以降を防ぐ
				}
			}

#pragma endregion

#pragma region Enemy1

			Vector2 playerCenter{
			player->Pos().x + player->Size().x * 0.5f,
			player->Pos().y - player->Size().y * 0.5f
			};
			// 画面(カメラ)の中心と幅の半分を渡す。敵は自分からは画面の外に出ない(置いていかれたら戻ってくる)
			if (isPlaying && enableCloud) {
				enemycloud->Move(playerCenter, camera->Pos().x, kWindowWidth * 0.5f);
			}
			if (isPlaying && enableSpark) {
				enemyspark->Move(playerCenter, camera->Pos(), Vector2(kWindowWidth * 0.5f, kWindowHeight * 0.5f));
			}
			if (isPlaying && enableCentipede) {
				enemycentipede->Move(playerCenter, camera->Pos().x, kWindowWidth * 0.5f);
			}

#pragma endregion

			// エフェクトを更新する
			effect.Update();

			float preJumpCount = player->JumpCount();

			// ビームを受けている間は、ジャンプも移動もできない(ブーメランは投げられるので、起点を壊して抜け出せる)
			if (isPlaying && !playerHeld) {
				player->Jump(inputKeys, inputPreKeys, *player->Velocity());
				player->Move(inputKeys, inputPreKeys, *player->Velocity(), pad);
			}
			pad->Input();

			// ジャンプカウントが増えたら鳴らす
			if (player->JumpCount() > preJumpCount) {
				sound.PlaySE(SE::Jump, 0.08f);
			}

			// 重力は常にかかる(攻撃中も、空中にいれば落ちる)
			player->UpdateGravity();

			// ジャンプカウントが0（地面にいる）なら鳴らす
			if (player->JumpCount() == 0 && preJumpCount > 0) {
				sound.PlaySE(SE::LandingJump);
			}

			//if (player->isSingleAttack())
			//{
			//	// パッド操作中の mouseDirection は純粋な方向なので、マウス用のスクロール補正は入れない
			//	const Vector2 scrollForAim = InputDevice::UsePad() ? Vector2{ 0.0f, 0.0f } : camera->ScrollPos();
			//	weapon->SingleAttack(weapon->Velocity(), mouseDirection, scrollForAim, isPadAttackTrigger/*, pad*/);
			//}

			//player->Defence();

			// 追加: プレイヤーがステージの外に出ないようにする(Player に ClampX を追加する必要あり)
			player->ClampX(0.0f, kWorldWidth);

			// 攻撃ボタンを押した瞬間にブーメランを投げる状態になる
			if (isPlaying) {
				player->UpdateAttack(mouseDirection);
			}

			// ブーメラン: 投げる → 飛行の更新 → キャッチ
			const Vector2 playerCenterNow{
				player->Pos().x + player->Size().x * 0.5f,
				player->Pos().y - player->Size().y * 0.5f
			};
			// 投げる処理
			if (isPlaying && player->isSingleAttack() && !weapon->IsFlying()) {
				weapon->Throw(playerCenterNow, mouseDirection, player->isRight());
			}
			if (!isDead && weapon->UpdateBoomerang(playerCenterNow)) {   // クリアのときは、ブーメランが戻るまで飛ばし続ける。やられたときは止める
				player->SetSingleAttack(false);   // キャッチ → 次の攻撃が可能に
				// ここにキャッチ成功の演出やクールタイム短縮を入れられる
				sound.StopSE(SE::Boomerang);
			}

			// 往路・復路が切り替わるたび(投げた瞬間も)に番号を進める
			if ((weapon->IsFlying() && !prevFlying) || (weapon->IsReturning() && !prevReturning)) {
				++boomerangPhaseId;
				if (weapon->IsFlying()) {
					sound.PlaySE(SE::Boomerang, 0.1f, true);
				}
			}
			prevFlying = weapon->IsFlying();
			prevReturning = weapon->IsReturning();

			Vector2 weaponCenter{
			weapon->Pos().x + weapon->Size().x * 0.5f,
			weapon->Pos().y - weapon->Size().y * 0.5f
			};

			if (weapon->IsCharged() && weapon->IsFlying()) {
				//effect.SpawnAnimatedParticles(weaponCenter.x, weaponCenter.y, thunderParams);
				effect.SpawnHitParticles(particleTexture, weaponCenter.x, weaponCenter.y, 8, 8, 3, 0xffdc00ff);
			}
			

#pragma region Collision

			const Rect playerRect = MakeRect(player->Pos(), player->Size());

			if (isPlaying) {   // 演出中は、当たり判定をしない(ここから)
				playerInvincible.Update();

				// 敵 → プレイヤー
				if (playerInvincible.IsReady()) {
					// 弾・電気玉・雷・誘導弾(無敵時間中は当たらずに通り抜ける)。両方の敵を必ず判定する
					// 当たった攻撃ごとにダメージが違う。同じフレームに複数当たったら、いちばん大きいダメージを1回だけ入れる
					bool attacked = false;
					float attackDamage = 0.0f;
					if (enableCloud) {
						CloudHit hit;
						if (enemycloud->HitsPlayer(playerRect, hit)) {
							attacked = true;
							if (hit.shot) { attackDamage = fmaxf(attackDamage, kBoss2ShotDamage); }
							if (hit.orbit) { attackDamage = fmaxf(attackDamage, kBoss2OrbitDamage); }
							if (hit.thunder) { attackDamage = fmaxf(attackDamage, kBoss2ThunderDamage); }
						}
					}
					if (enableSpark) {
						SparkHit hit;
						if (enemyspark->HitsPlayer(playerRect, hit)) {
							attacked = true;
							if (hit.shot) { attackDamage = fmaxf(attackDamage, kBoss1ShotDamage); }
							if (hit.homing) { attackDamage = fmaxf(attackDamage, kBoss1HomingDamage); }
						}
					}
					if (enableCentipede && enemycentipede->HitsPlayer(playerRect)) {
						attacked = true;
						attackDamage = fmaxf(attackDamage, kBoss3BeamDamage);   // 速いビーム
					}

					if (attacked) {
						player->Damage(attackDamage);
						playerInvincible.Start();
						effect.SpawnHitParticles(particleTexture, playerCenter.x, playerCenter.y, 8, 8, 60, 0xfff352FF);
						sound.PlaySE(SE::PlayerDamage, 0.2f);
					}
					else {
						// 接触ダメージ。敵の状態にかかわらず、重なっていれば入る(雲は分裂中なら2体とも)
						bool touched = false;
						float touchDamage = kContactDamage;
						if (enableCloud) {
							for (int i = 0; i < enemycloud->BodyCount(); ++i) {
								if (IsHit(playerRect, enemycloud->BodyRect(i))) { touched = true; }
							}
						}
						if (enableSpark && IsHit(playerRect, enemyspark->GetRect())) { touched = true; }
						if (enableCentipede) {
							const CentipedeTouch touch = enemycentipede->TouchesPlayer(playerRect);
							if (touch != CentipedeTouch::None) { touched = true; }
							if (touch == CentipedeTouch::Dash) { touchDamage = kBoss3DashDamage; }        // 体当たり
							if (touch == CentipedeTouch::Minion) { touchDamage = kBoss3SummonDamage; }    // ザコ敵
						}
						if (touched) {
							player->Damage(touchDamage);
							playerInvincible.Start();
							sound.PlaySE(SE::PlayerDamage, 0.2f);
							effect.SpawnHitParticles(particleTexture, playerCenter.x, playerCenter.y, 8, 8, 60, 0xfff352FF);
						}
					}
				}

				// 人型の敵のビーム: 連続で当たるので、無敵時間とは関係なく毎フレームダメージが入る。当たっている間は動けない
				{
					float beamDamage = 0.0f;
					playerHeld = enableSpark && enemyspark->HitsPlayerWithBeam(playerRect, beamDamage);
					if (beamDamage > 0.0f) {
						player->Damage(beamDamage);
						sound.PlaySE(SE::PlayerDamage, 0.1f);
						effect.SpawnHitParticles(particleTexture, playerCenter.x, playerCenter.y, 8, 8, 60, 0xfff352FF);
					}
				}

				// ムカデの広範囲ビーム: 当たっている間、毎フレームダメージが入る
				if (enableCentipede) {
					float bigBeamDamage = 0.0f;
					enemycentipede->HitsPlayerWithBigBeam(playerRect, bigBeamDamage);
					if (bigBeamDamage > 0.0f) {
						player->Damage(bigBeamDamage);
						sound.PlaySE(SE::PlayerDamage, 0.1f);
						effect.SpawnHitParticles(particleTexture, playerCenter.x, playerCenter.y, 8, 8, 60, 0xfff352FF);
					}
				}

				// 敵の攻撃 → 武器(ブーメラン): 当たっている間、電気ゲージが連続で溜まっていく(帯電中のダメージ計算より先に行う)
				if (weapon->IsFlying()) {
					const Rect weaponRectForElectric = MakeRect(weapon->Pos(), weapon->Size());
					bool electricHit = false;
					if (enableCloud && enemycloud->HitsWeapon(weaponRectForElectric)) { electricHit = true; }
					if (enableSpark && enemyspark->HitsWeapon(weaponRectForElectric)) { electricHit = true; }
					if (enableCentipede && enemycentipede->HitsWeapon(weaponRectForElectric)) { electricHit = true; }

					// &weaponCenter を渡すことで、雷エフェクトが飛んでいるブーメランに追従する
					if (electricHit && weapon->AddElectric()) {
						effect.SpawnAnimatedParticles(weaponCenter.x, weaponCenter.y, thunderParams, &weaponCenter);
						// まだ帯電していない（ゲージ溜め途中の）ときだけ通常の電気SEを鳴らす
						if (!weapon->IsCharged()) {
							sound.PlaySE(SE::WeaponElectric, 0.3f);
						}
					}
				}

				// 武器(ブーメラン) → 敵: ブーメランが敵に重なった瞬間だけダメージが入る(往路・復路は関係なし)
				// 重なっている間は連続で入らない。いったん離れて、また重なると、もう一度入る
				// (敵ごとに UpdateWeaponOverlap へ「いま重なっているか」を毎フレーム渡す。飛んでいないときは false を渡す)

				// ---- 雲の敵(分裂中は2体のどちらに重なってもHPは共通) ----
				if (enableCloud) {
					const bool flying = weapon->IsFlying();
					const Rect weaponRect = MakeRect(weapon->Pos(), weapon->Size());

					int overlappedBody = -1;   // 重なっている体(分裂中は2体)
					if (flying) {
						for (int i = 0; i < enemycloud->BodyCount(); ++i) {
							if (IsHit(weaponRect, enemycloud->BodyRect(i))) { overlappedBody = i; break; }
						}
					}

					if (enemycloud->UpdateWeaponOverlap(overlappedBody >= 0)) {
						const Vector2 bodyPos = enemycloud->BodyPos(overlappedBody);
						const Vector2 enemyCenter{
							bodyPos.x + enemycloud->Size().x * 0.5f,
							bodyPos.y - enemycloud->Size().y * 0.5f };

						const float damage = weapon->DamageMultiplier() * (weapon->IsReturning()
							? kWeaponDamage * kReturnDamageMultiplier
							: static_cast<float>(kWeaponDamage));
						enemycloud->Damage(damage);
						damagedTimer = 0;
						UIsDamage = damage;
						sound.PlaySE(SE::EnemyDamage, 0.2f);
						effect.SpawnHitParticles(particleTexture, enemyCenter.x, enemyCenter.y, 8, 8, 60, 0xfffafaFF);
						// 一定確率でリジェネのアイテムが敵の位置に出る
						if (Random::Chance(kDropChance)) {
							drops.push_back(HealDrop(enemyCenter, 0));
							// 回復アイテムが出る音
							sound.PlaySE(SE::HealingItem, 0.3f);
						}
					}

				}

				// ---- 人型の敵 ----
				if (enableSpark) {
					const bool flying = weapon->IsFlying();
					const Rect weaponRect = MakeRect(weapon->Pos(), weapon->Size());
					const float damage = weapon->DamageMultiplier() * (weapon->IsReturning()
						? kWeaponDamage * kReturnDamageMultiplier
						: static_cast<float>(kWeaponDamage));

					if (flying) {
						// ビームの起点: 当たると壊れる(1回の飛行で、軌道上の起点を何個でも壊せる)
						enemyspark->BreakBeamNodes(weaponRect);

						// 誘導弾: 耐久値が減る。同じ往路・復路では1回だけ
						enemyspark->DamageHoming(weaponRect, boomerangPhaseId, damage);
					}

					// 本体: 重なった瞬間だけ
					const bool overlapped = flying && IsHit(weaponRect, enemyspark->GetRect());
					if (enemyspark->UpdateWeaponOverlap(overlapped)) {
						const Vector2 enemyCenter = enemyspark->BodyCenter();
						enemyspark->Damage(damage);
						damagedTimer++;
						UIsDamage = damage;
						sound.PlaySE(SE::EnemyDamage, 0.2f);
						effect.SpawnHitParticles(particleTexture, enemyCenter.x, enemyCenter.y, 8, 8, 60, 0xff3d3dFF);
						if (Random::Chance(kDropChance)) {
							drops.push_back(HealDrop(enemyCenter, 0));
							// 回復アイテムが出る音
							sound.PlaySE(SE::HealingItem, 0.3f);
						}
					}

				}

				// ---- ムカデの敵 ----
				if (enableCentipede) {
					const bool flying = weapon->IsFlying();
					const Rect weaponRect = MakeRect(weapon->Pos(), weapon->Size());
					const float damage = weapon->DamageMultiplier() * (weapon->IsReturning()
						? kWeaponDamage * kReturnDamageMultiplier
						: static_cast<float>(kWeaponDamage));

					// ザコ敵: 当たると倒せる
					if (flying) {
						enemycentipede->DefeatMinions(weaponRect);
					}

					// 本体(どこかの節に重なっていれば「重なっている」): 重なった瞬間だけ
					Vector2 hitCenter{};
					float damageRate = 0.0f;
					const bool overlapped = flying && enemycentipede->FindBodyHit(weaponRect, hitCenter, damageRate);
					if (enemycentipede->UpdateWeaponOverlap(overlapped)) {
						enemycentipede->Damage(damage * damageRate);
						damagedTimer = 1;
						UIsDamage = damage * damageRate;
						sound.PlaySE(SE::EnemyDamage, 0.2f);
						effect.SpawnHitParticles(particleTexture, hitCenter.x, hitCenter.y, 8, 8, 60, 0xe6b422FF);
						if (Random::Chance(kDropChance)) {
							drops.push_back(HealDrop(hitCenter, 0));
							// 回復アイテムが出る音
							sound.PlaySE(SE::HealingItem, 0.3f);
						}
					}

				}

			}   // 演出中は、当たり判定をしない(ここまで)

#pragma endregion

#pragma region Heal

			//// 常備の回復: E キー or パッドの Y(押した瞬間)
			//flask.Update();
			//const bool healPressed = HealFlask::HealTrigger(inputKeys, inputPreKeys);
			//if (healPressed && flask.TryUse()) {
			//	player->Heal(flask.Amount());
			//}

			// リジェネ: 重ね掛けの数だけ、毎フレームの回復量が増える
			player->Heal(regen.Update());

			if (regen.isRegen()) {
				effect.SpawnRisingParticles(playerCenter.x, playerCenter.y, healParams);
			}

			// ドロップ: 落下・消滅の管理と、プレイヤーが触れたらリジェネ開始
			for (HealDrop& drop : drops) {
				drop.Update();
				if (drop.IsActive() && IsHit(playerRect, drop.GetRect())) {
					regen.AddStack();
					drop.Collect();   // その時点でアイテムは消える
					// 回復アイテムが出る音
					sound.PlaySE(SE::Eat);
				}
			}
			drops.erase(
				std::remove_if(drops.begin(), drops.end(), [](const HealDrop& drop) { return !drop.IsActive(); }),
				drops.end());

#pragma endregion

			// 追加: カメラの更新(プレイヤーの位置が確定した後、描画の前に行う)
			camera->SetZoom(cameraZoom);   // 演出で寄る
			camera->Update(Vector2(
				player->Pos().x + player->Size().x * 0.5f,
				player->Pos().y - player->Size().y * 0.5f));

			// ▼ ここに移動（ここなら weapon は必ず生成済み）
			float halfWidth = weapon->Size().x / 2.0f;
			float halfHeight = weapon->Size().y / 2.0f;
			Vector2 leftTop = { -halfWidth, -halfHeight };
			Vector2 rightTop = { halfWidth, -halfHeight };
			Vector2 leftBottom = { -halfWidth, halfHeight };
			Vector2 rightBottom = { halfWidth, halfHeight };

			rotateTheta += 0.4f;
			Matrix3x3 rotateMatrix = MakeRotateMatrix(rotateTheta);
			Matrix3x3 weaponTranslateMatrix = MakeTranslateMatrix(weapon->Pos());


			Matrix3x3 weaponMatrix = Multiply(rotateMatrix, weaponTranslateMatrix);

			Vector2 weaponLeftTopPos = Transform(leftTop, weaponMatrix);
			Vector2 weaponRightTopPos = Transform(rightTop, weaponMatrix);
			Vector2 weaponLeftBottomPos = Transform(leftBottom, weaponMatrix);
			Vector2 weaponRightBottomPos = Transform(rightBottom, weaponMatrix);


			// カメラ初期位置（最も下を映している状態）の画面下端のワールドY座標（-280.0f）
			const float kBackgroundBottomY = kCameraY - kWindowHeight * 0.5f;

			// 1枚目の背景の「左上」のワールド座標（下端を kBackgroundBottomY に合わせる）
			const Vector2 bgWorldLeftTop = { 0.0f, kBackgroundBottomY + kBgHeight };

			// カメラ越し（スクリーン座標）での1枚目の左上座標
			backgroundDrawPos = camera->WorldToScreen(bgWorldLeftTop);

			///
			/// ↑更新処理ここまで
			///


			///
			/// ↓描画処理ここから
			///

#ifdef _DEBUG

			// 仮背景
			//Novice::DrawBox(0, 0, kWindowWidth, kWindowHeight, 0.0f, 0x90ee90FF, kFillModeSolid);

			// 【仮】スクロールが分かりやすいよう、ステージに縦線を引く(不要になったら消してください)
			for (float x = 0.0f; x <= kWorldWidth; x += 240.0f) {
				DrawWorldLine(*camera, Vector2(x, 1000.0f), Vector2(x, 0.0f), 0x404040ff);
			}

#endif // DEBUG	

			// ----背景----
			// 使用する背景テクスチャを選択
			int currentBgTexture = boss1Background;
			if (enableCloud) {
				currentBgTexture = boss2Background;
			}
			else if (enableCentipede) {
				currentBgTexture = boss3Background;
			}

			// ステージ全体の幅(kWorldWidth)を埋める枚数分だけ横につなげて描画
			const int bgCount = static_cast<int>(kWorldWidth / kBgWidth) + 1;
			const int drawY = static_cast<int>(backgroundDrawPos.y);

			// カメラが寄っているときは、背景も同じだけ大きくする(つなぎ目に隙間が出ないよう、横だけ1pxぶん重ねる)
			const float bgZoom = camera->Zoom();
			for (int i = 0; i < bgCount; ++i) {
				const int drawX = static_cast<int>(backgroundDrawPos.x + kBgWidth * bgZoom * i);
				Novice::DrawSprite(drawX, drawY, currentBgTexture, bgZoom + 1.0f / kBgWidth, bgZoom, 0.0f, WHITE);
			}

#pragma region Enemy1

			if (enableCloud) {
				// 雷(予兆は落雷と同じ太さで、赤く点滅。落雷は黄色い柱)
				if (drawEnemyAttacks || !allStopAction) {
					std::vector<ThunderBolt> bolts;
					enemycloud->GetThunders(bolts);
					for (const ThunderBolt& bolt : bolts) {
						if (!bolt.isVisible) { continue; }   // 点滅で消えているフレームMakeRect
						if (bolt.isStriking)
						{

							DrawWorldBox(*camera, { bolt.rect.left, bolt.rect.top },
								{ bolt.rect.right - bolt.rect.left, bolt.rect.top - bolt.rect.bottom },
								enemyCloudThunderTexture, 4, frameCount, false, WHITE);
						}
						else
						{
							DrawWorldBox(*camera, { bolt.rect.left, bolt.rect.top },
								{ bolt.rect.right - bolt.rect.left, bolt.rect.top - bolt.rect.bottom },
								whiteTexture, 1, frameCount, false, 0xFF2020B0);
						}
					}
				}

				// 雲本体(分裂中は2体)。攻撃の予兆中は黄色くなる
				for (int i = 0; enemyScale > 0.0f && i < enemycloud->BodyCount(); ++i) {   // クリアでは縮んで消える
					DrawWorldBox(*camera, enemycloud->BodyPos(i), enemycloud->Size(), enemyCloudTexture, 2, frameCount, false,
						enemycloud->IsTelegraphing() ? 0xFFE040ff : WHITE, enemyScale);
				}

				// 単発弾(プレイヤーの方向を向いた長方形)
				if (drawEnemyAttacks || !allStopAction) {
					std::vector<AttackBox> bullets;
					enemycloud->GetBullets(bullets);
					for (const AttackBox& bullet : bullets) {
						DrawWorldRotatedBox(*camera, bullet.center, bullet.size, bullet.angle, enemyCloudBulletTexture, 4, frameCount, WHITE);
					}
				}

				// 回転する電気玉
				if (drawEnemyAttacks || !allStopAction) {
					std::vector<AttackCircle> circles;
					enemycloud->GetDamageCircles(circles);
					for (const AttackCircle& circle : circles) {
						Vector2 circleSize = { circle.radius * 2, circle.radius * 2 };
						DrawWorldBox(*camera, circle.center, circleSize, enemyCloudBallBulletTexture,
							2, frameCount, false, WHITE);
					}
				}
			}

			// ---- 人型の敵 ----
			if (enableSpark) {
				// ビーム(狙いの線 → 向きを固定した点滅 → 発射)
				if (drawEnemyAttacks) {
					std::vector<BeamDraw> beams;
					enemyspark->GetBeams(beams);
					for (const BeamDraw& beam : beams) {
						if (!beam.isVisible) { continue; }
						unsigned int color = 0xFF606090;// 狙いの線(プレイヤーを追う)
						if (beam.stage == BeamStage::Locked) // 向きを固定(点滅)
						{
							color = 0xFF2020D0;
							DrawWorldRotatedBox(*camera, beam.box.center, beam.box.size, beam.box.angle, whiteTexture, 1, frameCount, color);
						}
						if (beam.stage == BeamStage::Fire)// 発射中
						{
							color = WHITE;
							DrawWorldRotatedBox(*camera, beam.box.center, beam.box.size, beam.box.angle, enemyBeamTexture, 4, frameCount, color);
						}
						else
						{
							color = 0xFF606090;
							DrawWorldRotatedBox(*camera, beam.box.center, beam.box.size, beam.box.angle, whiteTexture, 1, frameCount, color);
						}
					}
				}

				// ビームの起点(ブーメランを当てると壊れる)
				if (drawEnemyAttacks) {
					std::vector<BeamNodeDraw> nodes;
					enemyspark->GetBeamNodes(nodes);
					for (const BeamNodeDraw& node : nodes) {
						DrawWorldBox(*camera, node.center, { node.radius * 2, node.radius * 2 }, enemyBeamNodeTexture, 1, frameCount, false, WHITE);
					}
				}

				// 本体。攻撃の予兆中は黄色くなる
				// (クリアでは、本体も杖も、本体の中心へ向かって縮んで消える)
				if (enemyScale > 0.0f) {
					DrawWorldBox(*camera, enemyspark->Pos(), enemyspark->Size(), enemySparkTexture, 4, frameCount, false, WHITE, enemyScale);

					// 杖(本体の手前に描く)
					const StaffDraw staff = enemyspark->GetStaff();
					const Vector2 bodyCenter = enemyspark->BodyCenter();
					const Vector2 staffCenter = {
						bodyCenter.x + (staff.center.x - bodyCenter.x) * enemyScale,
						bodyCenter.y + (staff.center.y - bodyCenter.y) * enemyScale };
					DrawWorldStaff(*camera, staffCenter, staff.size, staff.angle, enemyStaffTexture, WHITE, enemyScale);
				}

				// 単発弾
				if (drawEnemyAttacks) {
					std::vector<AttackBox> bullets;
					enemyspark->GetBullets(bullets);
					for (const AttackBox& bullet : bullets) {
						DrawWorldRotatedBox(*camera, bullet.center, bullet.size, bullet.angle, enemyBulletTexture, 4, frameCount, WHITE);
					}
				}

				// 誘導弾(耐久値が減ると透明度が変わる)
				if (drawEnemyAttacks) {
					std::vector<HomingDraw> homings;
					enemyspark->GetHoming(homings);
					for (const HomingDraw& homing : homings) {
						DrawWorldBox(*camera, homing.center, { homing.radius * 2, homing.radius * 2 }, enemyHomingBulletTexture, 2, frameCount, false, homing.hpRatio > 0.5f ? WHITE : 0xFFFFFF80);
					}
				}
			}

#pragma endregion

			// ---- ムカデの敵 ----
			if (enableCentipede) {
				const int centipedeGraph = enemycentipede->GraphHandle();

				// 下向きの広範囲ビーム(予兆は赤く点滅)
				CentipedeBigBeamDraw bigBeam{};
				if (drawEnemyAttacks && enemycentipede->GetBigBeam(bigBeam) && bigBeam.isVisible) {
					if (bigBeam.isFiring)
					{
						DrawWorldBox(*camera, { bigBeam.rect.left, bigBeam.rect.top },
							{ bigBeam.rect.right - bigBeam.rect.left, bigBeam.rect.top - bigBeam.rect.bottom },
							enemyCentipedeBigBeamTexture, 1, frameCount, false, WHITE);
					}
					else//予兆
					{
						DrawWorldBox(*camera, { bigBeam.rect.left, bigBeam.rect.top },
							{ bigBeam.rect.right - bigBeam.rect.left, bigBeam.rect.top - bigBeam.rect.bottom },
							whiteTexture, 1, frameCount, false, 0xFF202060);
					}
				}

				// 体当たり・速いビームの予兆の線
				CentipedeAimDraw aim{};
				if (drawEnemyAttacks && enemycentipede->GetAimLine(aim) && aim.isVisible) {
					DrawWorldRotatedBox(*camera, aim.box.center, aim.box.size, aim.box.angle,
						whiteTexture, 1, frameCount, aim.isLocked ? 0xFF2020D0 : 0xFF606090);
				}

				// 体。電気を帯びている間は点滅、チャージ中はだんだん白くなる
				{
					static int electricFrame = 0;
					++electricFrame;
					const bool flash = enemycentipede->IsElectrified() && (electricFrame / 3) % 2 == 0;
					const float charge = enemycentipede->ChargeRatio();

					std::vector<CentipedeSegmentDraw> segments;
					enemycentipede->GetSegments(segments);
					for (const CentipedeSegmentDraw& segment : segments) {
						unsigned int color = WHITE;   // ふだんは画像の色のまま。状態に合わせて色を重ねる
						if (charge > 0.66f) { color = 0x60E0FFff; }
						else if (charge > 0.33f) { color = 0xB0F0FFff; }
						if (enemycentipede->IsTelegraphing()) { color = 0xFFE040ff; }
						if (enemycentipede->IsElectrified()) { color = flash ? WHITE : 0x40E0FFff; }
						if (enemyScale > 0.0f) {   // クリアでは縮んで消える
							DrawCentipedeSegment(*camera, segment, centipedeGraph, color, enemyScale);
						}
					}
				}

				// ザコ敵
				if (drawEnemyAttacks) {
					std::vector<Minion> minionStructs;
					enemycentipede->GetMinions(minionStructs);
					for (const Minion& minion : minionStructs) {
						DrawWorldBox(*camera, { minion.pos.x, minion.pos.y }, { minion.size.x, minion.size.y },
							enemyCentipedeMinionTexture, 2, frameCount, minion.isRight, WHITE);
					}
				}

				// 速いビーム
				if (drawEnemyAttacks) {
					std::vector<AttackBox> beams;
					enemycentipede->GetFastBeams(beams);
					for (const AttackBox& beam : beams) {
						DrawWorldRotatedBox(*camera, beam.center, beam.size, beam.angle, enemyCentipedeBulletTexture, 1, frameCount, WHITE);
					}
				}
			}

			// 回復アイテム(ドロップ)
			for (const HealDrop& drop : drops) {
				if (drop.ShouldDraw()) {
					DrawWorldBox(*camera, drop.Pos(), drop.Size(), dropHealTexture, 1, frameCount, false, WHITE);
				}
			}

			// ----プレイヤーの描画----
			if (battlePhase == BattlePhase::ClearZoom) {   // クリア: 手を挙げた姿(攻撃モーションの1コマ目)
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerAttackTexture, 3, 0, player->isRight(), WHITE);
			}
			else if (isDead) {   // やられた
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerGameOverTexture, 4, player->GameOverFrame(), player->isRight(), WHITE);
			}
			else if (player->isAttack()) {//攻撃時
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerAttackTexture, 4, player->AttackFrame(), player->isRight(), WHITE);
			}
			else if (player->isJump()) {//ジャンプ時
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerJumpTexture, 4, frameCount, player->isRight(), WHITE);
			}
			else if (isPlaying && player->PressMove()) {//移動
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerRunTexture, 4, frameCount, player->isRight(), WHITE);
			}
			else {//攻撃、ガード無し（通常）
				DrawWorldBox(*camera, player->Pos(), player->Size(), playerIdleTexture, 4, frameCount, player->isRight(), WHITE);
			}

			// ブーメランの予測線: 手元に無い時も常に。いま投げたらこの軌道で飛ぶ(往路 + 折り返しのカーブまで)
			if (isPlaying && player->HP() > 0.0f) {
				Vector2 aimDirection{};
				player->CalcAimDirection(aimDirection);
				std::vector<Vector2> predictionDots;
				weapon->PredictTrajectory(playerCenterNow, aimDirection, player->isRight(), kPredictionSpacing, predictionDots);
				DrawPredictionDots(*camera, predictionDots, predictionTexture);
			}

			// 武器の描画（weapon->Pos() が左上基準の場合）
			if (weapon->IsActive()) {				
				if (weapon->IsCharged()) {
					DrawWorldRotatedBox(*camera, weaponCenter, weapon->Size(), rotateTheta, weaponElectricTexture, 2, frameCount, 0xffffffff);
				}
				else {
					DrawWorldRotatedBox(*camera, weaponCenter, weapon->Size(), rotateTheta, weaponNomalTexture, 1, frameCount, 0xffffffff);
				}
			}


			
			// 地面
			//DrawWorldLine(*camera, line->StartPos(), line->EndPos(), 0xffffffff);

			// ====エフェクトの描画====
			effect.Draw(*camera);


			if (isPlaying) {   // 演出中は、HPバーなどを隠す
				UI->Show();
				UI->HPbarsPos(player, weapon, enemyspark, enemycloud, enemycentipede, nextScene);

				if (player->DashCoolTimer() > 0)
				{
					UI->DashGagePos(player, *camera);
				}
			}
			if (allStopAction) {

				menuPauseAction = pauseScenes.Update(menu.moveY, menu.confirm);
				if (!InputDevice::UsePad()) {//キーボード時
					
					if ( (keys[DIK_SPACE] && !preKeys[DIK_SPACE]) && (battlePhase == BattlePhase::PAUSESCENE && menuPauseAction == PauseScenes::Action::CONTINUE)) {
						beforeScene = scene;
						battlePhase = BattlePhase::Playing;
					}
					
				}
				else {
					
					if ((InputDevice::IsTriggerButton(kPadButton10)) && (/**/battlePhase == BattlePhase::PAUSESCENE && menuPauseAction == PauseScenes::Action::CONTINUE)) {
						beforeScene = scene;
						battlePhase = BattlePhase::Playing;

					}
					
				}
				if (menuPauseAction == PauseScenes::Action::CONTINUE) {
					if (beforeScene == SCENE_STAGE1) {
						beforeScene = scene;
						nextScene = SCENE_STAGE1;
					}
					else if (beforeScene == SCENE_STAGE2) {
						beforeScene = scene;
						nextScene = SCENE_STAGE2;
					}
					else if (beforeScene == SCENE_STAGE3) {
						beforeScene = scene;
						nextScene = SCENE_STAGE3;
					}
				}
				else if (menuPauseAction == PauseScenes::Action::SETTING) {
					beforeScene = scene;
					nextScene = SCENE_GAME_SETTING;
				}
				else if (menuPauseAction == PauseScenes::Action::StageSelect) {
					beforeScene = scene;
					nextScene = SCENE_STAGE_SELECT;
				}
				else if (menuPauseAction == PauseScenes::Action::Title) {
					beforeScene = scene;
					nextScene = SCENE_TITLE;
				}
				else if (menuPauseAction == PauseScenes::Action::Exit) {
					isExitRequested = true;
				}

				Novice::DrawBox(
					static_cast<int>(kScreenMin.x), static_cast<int>(kScreenMin.y),
					static_cast<int>(kScreenMax.x), static_cast<int>(kScreenMax.y),
					0.0f, 0x000000A0, kFillModeSolid
				);
				pauseScenes.Draw((kWindowWidth - PauseScenes::kFrameWidth) / 2, kDeadMenuY / 4);
			}
			// ---- 演出: 暗くする・文字・メニュー ----
			else if (isClear) {
				// 黒の半透明をだんだん濃くする(最大でも、後ろが少し透ける)
				if (battlePhase == BattlePhase::ClearZoom) {
					const int overlayAlpha = static_cast<int>(kClearOverlayMaxAlpha * Clamp01(static_cast<float>(phaseTimer) / kClearDarkFrames));
					Novice::DrawBox(0, 0, kWindowWidth, kWindowHeight, 0.0f, 0x00000000u | static_cast<unsigned int>(overlayAlpha), kFillModeSolid);
				}

				// 「ステージクリア」: 上から落ちて、弾んで止まる
				if (battlePhase == BattlePhase::ClearZoom && phaseTimer >= kClearTextDelay) {
					const float sinceText = static_cast<float>(phaseTimer - kClearTextDelay);
					const float textY = kClearTextStartY + (kClearTextRestY - kClearTextStartY) * EaseOutBounce(Clamp01(sinceText / kClearTextDropFrames));
					const int textAlpha = static_cast<int>(255.0f * Clamp01(sinceText / 20.0f));
					Novice::DrawSprite((kWindowWidth - kStageClearImageWidth) / 2, static_cast<int>(textY), stageClearTexture,
						1.0f, 1.0f, 0.0f, 0xFFFFFF00u | static_cast<unsigned int>(textAlpha));
				}

				// メニュー: プレイヤーのいない側に出す
				const int menuX = isMenuOnLeft ? kClearMenuSideMargin : kWindowWidth - ResultMenu::kFrameWidth - kClearMenuSideMargin;
				resultMenu.Draw(menuX, kClearMenuY, menuAlpha);
			}
			else if (isDead) {
				// 画面を黒く暗転 → 黒から ゲームオーバーの画像が浮かぶ → メニュー
				int overlayAlpha = 255;
				if (battlePhase == BattlePhase::DeadZoom) {
					overlayAlpha = static_cast<int>(255.0f * Clamp01(static_cast<float>(phaseTimer - kDeadFadeStart) / (kDeadZoomFrames - kDeadFadeStart)));
				}
				Novice::DrawBox(0, 0, kWindowWidth, kWindowHeight, 0.0f, 0x00000000u | static_cast<unsigned int>(overlayAlpha), kFillModeSolid);

				if (battlePhase == BattlePhase::DeadImage) {
					const int imageAlpha = static_cast<int>(255.0f * Clamp01(static_cast<float>(phaseTimer) / kDeadImageFadeFrames));
					Novice::DrawSprite(0, 0, gameOverBackground, 1.0f, 1.0f, 0.0f, 0xFFFFFF00u | static_cast<unsigned int>(imageAlpha));
				}
				resultMenu.Draw((kWindowWidth - ResultMenu::kFrameWidth) / 2, kDeadMenuY, menuAlpha);
			}
			else if(!allStopAction){
				Vector2 bottanSize = { 485.0f,64.0f };
				Vector2 drawSize = { 320.0f,54.0f };
				if (!InputDevice::UsePad()) {
					Novice::DrawQuad(
						static_cast<int>(kScreenMin.x+20), static_cast<int>(kScreenMin.y + 20),
						static_cast<int>(drawSize.x + 20), static_cast<int>(kScreenMin.y + 20),
						static_cast<int>(kScreenMin.x + 20), static_cast<int>(drawSize.y + 20),
						static_cast<int>(drawSize.x + 20), static_cast<int>(bottanSize.y + 20),
						static_cast<int>(bottanSize.x), 0,
						static_cast<int>(bottanSize.x), static_cast<int>(bottanSize.y),
						pauseSceneBottanTexture, WHITE);

				}
				else {
					Novice::DrawQuad(
						static_cast<int>(kScreenMin.x + 20), static_cast<int>(kScreenMin.y + 20),
						static_cast<int>(drawSize.x + 20), static_cast<int>(kScreenMin.y + 20),
						static_cast<int>(kScreenMin.x + 20), static_cast<int>(drawSize.y + 20),
						static_cast<int>(drawSize.x + 20), static_cast<int>(bottanSize.y + 20),
						static_cast<int>(0), 0,
						static_cast<int>(bottanSize.x), static_cast<int>(bottanSize.y),
						pauseSceneBottanTexture, WHITE);

				}
			}



#ifdef _DEBUG
			Novice::ScreenPrintf(500, 20, "DamageTime: %d", damagedTimer);
#endif
#ifdef _DEBUG
			Novice::ScreenPrintf(0, 0, "JumpCount:%.1f", player->JumpCount());
			if (weapon->IsFlying()) {//攻撃時
				Novice::ScreenPrintf(0, 20, "Acction:Attack");

			}
			else {//攻撃、ガード無し
				Novice::ScreenPrintf(0, 20, "Acction:None");

			}
			Novice::ScreenPrintf(0, 60, "PlayerHP:%.1f", player->HP());
			Novice::ScreenPrintf(200, 60, "PlayerSpeed:%.1f %.1f", player->Velocity()->x, player->Velocity()->y);
			Novice::ScreenPrintf(0, 80, "EnemyCloudHP:%.1f", enemycloud->Hp());
			Novice::ScreenPrintf(200, 80, "EnemySparkHP:%.1f", enemyspark->Hp());
			Novice::ScreenPrintf(0, 180, "Cloud:%s  Bodies:%d", enemycloud->StateName(), enemycloud->BodyCount());
			Novice::ScreenPrintf(0, 260, "Spark:%s  HP:%.1f  Homing:%d  Held:%d", enemyspark->StateName(), enemyspark->Hp(), enemyspark->HomingCount(), playerHeld ? 1 : 0);
			Novice::ScreenPrintf(0, 280, "Centipede:%s  HP:%.1f  Minions:%d", enemycentipede->StateName(), enemycentipede->Hp(), enemycentipede->MinionCount());
			Novice::ScreenPrintf(0, 120, "Camera:%.1f %.1f", camera->Pos().x, camera->Pos().y);
			Novice::ScreenPrintf(0, 300, "Electric:%.0f/%.0f  Charged:%d  Left:%d", weapon->ElectricGauge(), weapon->electric.gaugeMax, weapon->IsCharged() ? 1 : 0, weapon->ChargedFramesLeft());
			//Novice::ScreenPrintf(0, 140, "Flask:%s  Regen:x%d", flask.IsReady() ? "READY" : "COOLDOWN", regen.Stacks());
			Novice::ScreenPrintf(0, 160, "Input:%s  (Kで切り替え)", InputDevice::UsePad() ? "PAD" : "KEYBOARD+MOUSE");

			pad->Show();
			player->Show();

#endif


			///
			/// ↑描画処理ここまで
			///

			// 勝敗の判定(通常の戦闘中だけ)。やられたらゲームオーバーの演出、敵を倒したらクリアの演出へ
			// (演出が終わると、結果のメニューで選んだ場面へ移る)
			if (battlePhase == BattlePhase::Playing) {
				if (player->HP() <= 0.0f) {
					battlePhase = BattlePhase::DeadZoom;
					phaseTimer = 0;
					sound.StopBGM();
					sound.StopAllSE();

					winLossStartSETimer.Start();
					isWinLossSEPending = true;
					pendingWinLossSE = SE::GameOver; // ゲームオーバーSEを予約
				}
				else if ((enableSpark && enemyspark->Hp() <= 0.0f) || (enableCloud && enemycloud->Hp() <= 0.0f) ||
					(enableCentipede && enemycentipede->Hp() <= 0.0f)) {
					battlePhase = BattlePhase::ClearWait;
					phaseTimer = 0;
					sound.StopBGM();
					sound.StopAllSE();

					winLossStartSETimer.Start();
					isWinLossSEPending = true;
					pendingWinLossSE = SE::StageClear; // クリアSEを予約
				}
			}
			break;

		}

		case SCENE_GAME_CLEAR:
			///
			/// 更新処理
			///
			if (menu.confirm) {
				nextScene = SCENE_STAGE_SELECT;
			}
			///
			/// 描画処理
			///
			Novice::DrawBox(0, 0, kWindowWidth, kWindowHeight, 0.0f, 0xFFE699FF, kFillModeSolid);


#ifdef _DEBUG
			Novice::ScreenPrintf(0, 0, "Scene: GAME CLEAR");
			Novice::ScreenPrintf(0, 20, "Input: %s", InputDevice::UsePad() ? "PAD" : "KEYBOARD");
#endif
			break;

		case SCENE_GAME_OVER:
			///
			/// 更新処理
			///
			if (menu.confirm) {
				nextScene = SCENE_STAGE_SELECT;
			}
			///
			/// 描画処理
			///
			Novice::DrawBox(0, 0, kWindowWidth, kWindowHeight, 0.0f, 0x7A1F2BFF, kFillModeSolid);
			Novice::DrawSprite(0, 0, gameOverBackground, 1.0f, 1.0f, 0.0f, WHITE);

#ifdef _DEBUG
			Novice::ScreenPrintf(0, 0, "Scene: GAME OVER");
			Novice::ScreenPrintf(0, 20, "Input: %s", InputDevice::UsePad() ? "PAD" : "KEYBOARD");
#endif

			break;
		}

		// 結果メニューで選ばれたものを実行する
		switch (menuResultAction) {
		case ResultMenu::Action::Retry:
			// 同じステージを、すべてリセットして最初から
			if (scene >= SCENE_STAGE1 && scene <= SCENE_STAGE3) {
				sound.StopBGM();
				sound.StopAllSE();
				startStage(scene - SCENE_STAGE1);
			}
			break;
		case ResultMenu::Action::StageSelect:
			sound.StopBGM();
			sound.StopAllSE();
			nextScene = SCENE_STAGE_SELECT;
			break;
		case ResultMenu::Action::Title:
			sound.StopBGM();
			sound.StopAllSE();
			nextScene = SCENE_TITLE;
			break;
		case ResultMenu::Action::Exit:
			sound.StopBGM();
			sound.StopAllSE();
			isExitRequested = true;
			break;
		case ResultMenu::Action::None:
			break;
		}
		switch (menuPauseAction) {
		case PauseScenes::Action::CONTINUE:
				if (beforeScene == SCENE_STAGE1) {
					beforeScene = scene;
					nextScene = SCENE_STAGE1;
				}
				else if (beforeScene == SCENE_STAGE2) {
					beforeScene = scene;
					nextScene = SCENE_STAGE2;
				}
				else if (beforeScene == SCENE_STAGE3) {
					beforeScene = scene;
					nextScene = SCENE_STAGE3;
				}
			
			break;
		case PauseScenes::Action::SETTING:
			nextScene = SCENE_GAME_SETTING;
			break;
		case PauseScenes::Action::StageSelect:
			nextScene = SCENE_STAGE_SELECT;
			sound.StopBGM();
			break;
		case PauseScenes::Action::Title:
			nextScene = SCENE_TITLE;
			sound.StopBGM();
			break;
		case PauseScenes::Action::Exit:
			isExitRequested = true;
			break;
		case PauseScenes::Action::None:
			break;
		}

		// シーンの切り替え。戦闘に入るときは、ステージを作り直す
		if (nextScene != scene) {
			if (scene == SCENE_TITLE) {
				sound.StopAllSE();   // タイトルで鳴っている音(ブーメランなど)を止める
			}
			if (nextScene == SCENE_TITLE) {
				startTitle(isTitleSubScene(scene));   // クレジットなどから戻ったときだけ、ロゴは光ったまま
			}
			else if (nextScene >= SCENE_STAGE1 && nextScene <= SCENE_STAGE3) {
				startStage(nextScene - SCENE_STAGE1);
			}
			scene = nextScene;
		}
		/*Novice::ScreenPrintf(0, 0, ":Scene:%d", beforeScene);
		Novice::ScreenPrintf(0, 20, ":menuPauseAction:%d", menuPauseAction);
		Novice::ScreenPrintf(0, 40, ":battlePhase:%d", battlePhase);*/
		// フレームの終了
		Novice::EndFrame();

		// ESCキーが押されたらループを抜ける
		if (isExitRequested /*|| (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0)*/) {
			break;
		}
	}

	delete enemycloud;
	delete enemyspark;
	delete enemycentipede;
	delete weapon;
	delete player;
	delete camera;

	// ライブラリの終了
	Novice::Finalize();
	return 0;
}