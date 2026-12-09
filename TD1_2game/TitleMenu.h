#pragma once

class Sound;

// タイトルのメニュー(PLAY GAME / EXIT GAME)
// 画像は、1枚が kFrameWidth x kFrameHeight の絵を横に並べたスプライトシート。
// n 枚目は「n 番目の項目を選んでいる」絵なので、カーソルの絵は別に要らない(結果メニューと同じ)
// 操作は結果メニューと同じ(上下で選ぶ・端でループ・決定)。入力は main の ReadMenuInput の結果を渡す
//
// 項目を増やすとき: Action に項目を足す → kItemCount を増やす → Update の switch に足す → 画像の横に1枚足す
class TitleMenu
{
public:
	enum class Action {
		None,       // まだ決定されていない
		PlayGame,   // ゲームを始める(ステージ選択へ)
		SETTING,       // ゲーム設定（操作端末切り替え）
		Exit,       // ゲームを終わる
	};

	static constexpr int kItemCount = 3;   // 項目の数(上から PLAY GAME / EXIT GAME)

	// 最初に1回。graphHandle: メニューの画像 / frameWidth・frameHeight: 1枚の大きさ(px) / sound: SE を鳴らす(nullptr なら鳴らさない)
	void Init(int graphHandle, int frameWidth, int frameHeight, Sound* sound);

	// メニューを出すたびに呼ぶ。カーソルを一番上に戻し、出た直後の数フレームは決定を受け付けない
	void Reset();

	// 毎フレーム、メニューが見えている間だけ呼ぶ。moveY: -1 上 / +1 下 / 0 なし、confirm: 決定を押した瞬間
	// 決定されたフレームだけ、選ばれた項目を返す。それ以外は None
	Action Update(int moveY, bool confirm);

	// x, y: 左上の画面の位置 / alpha: 濃さ(0〜255)
	void Draw(int x, int y, int alpha) const;

	int FrameWidth() const { return frameWidth_; }
	int FrameHeight() const { return frameHeight_; }
	int Cursor() const { return cursor_; }

private:
	static constexpr int kInputLockFrames = 30;   // 出た直後に、決定を受け付けない時間(押しっぱなしのボタンで勝手に決まらないように)

	int graphHandle_ = -1;
	int frameWidth_ = 576;
	int frameHeight_ = 352;
	Sound* sound_ = nullptr;
	int cursor_ = 0;
	int lockFrames_ = 0;
};