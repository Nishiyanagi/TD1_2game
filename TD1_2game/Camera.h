#pragma once
#include "Vector2.h"
#include "Matrix3x3.h"

// 横スクロールのカメラ
// ワールド座標(Y上向き)を、行列でスクリーン座標(Y下向き)に変換する
class Camera
{
public:
	// position: カメラの中心にあたるワールド座標
	// screenSize: 画面のサイズ(px)
	// worldWidth: ステージ全体の幅
	Camera(Vector2 position, Vector2 screenSize, float worldWidth, float minY, float maxY);

	// targetPos(プレイヤーの中心など)を追いかける。毎フレーム、描画の前に呼ぶ
	void Update(const Vector2& targetPos);

	// ワールド座標 → スクリーン座標
	Vector2 WorldToScreen(const Vector2& worldPos) const;

	// スクリーン座標 → ワールド座標(マウス位置をワールドで使いたいとき用)
	Vector2 ScreenToWorld(const Vector2& screenPos) const;

	const Vector2& Pos() const { return pos_; }

	// 拡大率(1.0 が通常。大きいほど寄る。画面の中心を基準に拡大する)。Update で行列に反映される
	void SetZoom(float zoom) { zoom_ = (zoom < 0.1f) ? 0.1f : zoom; }
	float Zoom() const { return zoom_; }

	Vector2 ScrollPos();
private:
	void ClampToWorld();   // カメラがステージの外を映さないようにする
	Vector2 ClampTarget(const Vector2& target) const;   // 追いかける目標を、カメラが映せる範囲に収める
	void UpdateMatrix();   // ビュー × 拡縮 × 正射影 × ビューポート を作り直す
	float MinCenterY() const;   // 拡大率に合わせた、カメラ中心Yの下限(拡大しても、通常より下は映さない)
	float MaxCenterY() const;   // 拡大率に合わせた、カメラ中心Yの上限

	Vector2 pos_{};          // カメラの中心(ワールド座標)
	Vector2 scrollPos_{};
	Vector2 screenSize_{};
	float worldWidth_ = 0.0f;
	Matrix3x3 vpMatrix_{};   // ワールド → スクリーンの合成行列
	float zoom_ = 1.0f;      // 拡大率
	float minY_ = 0.0f;   // カメラ中心Yの下限
	float maxY_ = 0.0f;   // カメラ中心Yの上限

	static constexpr float kEdgeMarginX = 450.0f; // 左右の画面端から何pxのラインを越えたらスクロールするか
	static constexpr float kEdgeMarginY = 200.0f; // 上下の画面端から何pxのラインを越えたらスクロールするか

	static constexpr float kFollow = 0.1f;  // 追従のなめらかさ(0〜1。小さいほどゆっくり)
	static constexpr float kFollowY = 0.06f; // 縦の追従(横よりゆっくり。落ちるときに、カメラが一緒に下がって落下が遅く見えるのを抑える)
};