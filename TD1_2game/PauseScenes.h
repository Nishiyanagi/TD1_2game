#pragma once
class Sound;

// クリア・ゲームオーバーの結果メニュー(RETRY / STAGE SELECT / RETURN TO TITLE / EXIT GAME)
// 画像は 576x352 を横に4枚並べたスプライトシート。n 枚目は「n 番目の項目を選んでいる」絵なので、カーソルの絵は別に要らない
class PauseScenes
{
public:
	enum class Action {
		None,          // まだ決定されていない
		CONTINUE,         // もう一度同じステージを、最初から(画像では CONTINUE と書いてある)
		SETTING,         // 設定画面へ
		StageSelect,   // ステージ選択へ
		Title,         // タイトルへ
		Exit,          // ゲームを終わる
	};

	static constexpr int kItemCount = 5;        // 項目の数
	static constexpr int kFrameWidth = 576;     // 1枚の大きさ
	static constexpr int kFrameHeight = 352;

	// 最初に1回。graphHandle: メニューの画像 / sound: カーソルの移動と決定のSEを鳴らす(nullptr なら鳴らさない)
	void Init(int graphHandle, Sound* sound);

	// メニューを出すたびに呼ぶ。カーソルを一番上に戻し、出た直後の数フレームは決定を受け付けない
	void Reset();

	// 毎フレーム、メニューが見えている間だけ呼ぶ。moveY: -1 上 / +1 下 / 0 なし(押した瞬間だけ)、confirm: 決定を押した瞬間
	// 決定されたフレームだけ、選ばれた項目を返す。それ以外は None
	Action Update(int moveY, bool confirm);

	// x, y: 左上の画面の位置 / alpha: 濃さ(0〜255)
	void Draw(int x, int y, int alpha) const;

	int Cursor() const { return cursor_; }

private:
	static constexpr int kInputLockFrames = 30;   // 出た直後に、決定を受け付けない時間(押しっぱなしのボタンで勝手に決まらないように)

	int graphHandle_ = -1;
	Sound* sound_ = nullptr;
	int cursor_ = 0;        // 選んでいる項目(0 から。上から順に CONTINUE / SETTING /StageSelect / Title / Exit)
	int lockFrames_ = 0;
};
