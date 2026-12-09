#include "Camera.h"
#include "Player.h"
#include <Novice.h>

Camera::Camera(Vector2 position, Vector2 screenSize, float worldWidth, float minY, float maxY)
	: pos_{ position },
	scrollPos_{ 0.0f,0.0f },
	screenSize_{ screenSize },
	worldWidth_{ worldWidth },
	minY_{ minY },
	maxY_{ maxY }
{
	ClampToWorld();
	UpdateMatrix();
}

void Camera::Update(const Vector2& targetPos)
{
	Vector2 desiredPos = pos_;

	if (zoom_ > 1.0f) {
		// クリア・ゲームオーバー演出のズーム中は、プレイヤーが画面中央に来るように追う
		desiredPos = targetPos;
	}
	else {
		// 画面中心から「スクロール開始ライン」までの距離
		const float limitX = (screenSize_.x * 0.5f) - kEdgeMarginX;
		const float limitY = (screenSize_.y * 0.5f) - kEdgeMarginY;

		// 横方向: 左右のラインを越えた分だけカメラの目標位置を押し出す
		const float diffX = targetPos.x - pos_.x;
		if (diffX > limitX) {
			desiredPos.x = targetPos.x - limitX;
		}
		else if (diffX < -limitX) {
			desiredPos.x = targetPos.x + limitX;
		}

		// 縦方向: 上下のラインを越えた分だけカメラの目標位置を押し出す
		const float diffY = targetPos.y - pos_.y;
		if (diffY > limitY) {
			desiredPos.y = targetPos.y - limitY;
		}
		else if (diffY < -limitY) {
			desiredPos.y = targetPos.y + limitY;
		}
	}

	// 追いかける目標を、先にカメラが映せる範囲に収めておく
	const Vector2 target = ClampTarget(desiredPos);

	// ガクッとならないよう、少しずつ近づける(縦は横よりゆっくり)
	pos_.x += (target.x - pos_.x) * kFollow;
	pos_.y += (target.y - pos_.y) * kFollowY;

	ClampToWorld();
	UpdateMatrix();
}

Vector2 Camera::ClampTarget(const Vector2& target) const
{
	Vector2 result = target;

	// 横: ステージが画面より狭いときは中央、広いときはステージの端まで(拡大しているときは、映る範囲が狭くなる)
	const float halfWidth = screenSize_.x * 0.5f / zoom_;
	if (worldWidth_ <= screenSize_.x / zoom_) {
		result.x = worldWidth_ * 0.5f;
	}
	else if (result.x < halfWidth) {
		result.x = halfWidth;
	}
	else if (result.x > worldWidth_ - halfWidth) {
		result.x = worldWidth_ - halfWidth;
	}

	// 縦
	if (result.y < MinCenterY()) { result.y = MinCenterY(); }
	else if (result.y > MaxCenterY()) { result.y = MaxCenterY(); }

	return result;
}

Vector2 Camera::ScrollPos() {
	return scrollPos_;
}
Vector2 Camera::WorldToScreen(const Vector2& worldPos) const
{
	return Transform(worldPos, vpMatrix_);
}

Vector2 Camera::ScreenToWorld(const Vector2& screenPos) const
{
	return Transform(screenPos, Inverse(vpMatrix_));
}

float Camera::MinCenterY() const
{
	// 拡大していないときの下端(minY_ - 画面の半分)より下は映さない。拡大すると映る範囲が狭くなるので、その分カメラは下がれる
	const float halfHeight = screenSize_.y * 0.5f;
	return minY_ - halfHeight * (1.0f - 1.0f / zoom_);
}

float Camera::MaxCenterY() const
{
	const float halfHeight = screenSize_.y * 0.5f;
	return maxY_ + halfHeight * (1.0f - 1.0f / zoom_);
}

void Camera::ClampToWorld()
{
	const float halfWidth = screenSize_.x * 0.5f / zoom_;
	// ステージが画面より狭いときは中央に固定
	if (worldWidth_ <= screenSize_.x / zoom_) {
		pos_.x = worldWidth_ * 0.5f;
		return;
	}

	if (pos_.x < halfWidth) {
		pos_.x = halfWidth;
	}
	else if (pos_.x > worldWidth_ - halfWidth) {
		pos_.x = worldWidth_ - halfWidth;
	}
	/*Novice::ScreenPrintf(500, 0, "worldWidth_:%f", worldWidth_);*/

	// 縦の範囲を制限
	if (pos_.y < MinCenterY()) { pos_.y = MinCenterY(); }
	else if (pos_.y > MaxCenterY()) { pos_.y = MaxCenterY(); }
}

void Camera::UpdateMatrix()
{
	const float halfWidth = screenSize_.x * 0.5f;
	const float halfHeight = screenSize_.y * 0.5f;

	// ビュー行列: カメラのワールド行列の逆行列
	const Matrix3x3 viewMatrix = Inverse(MakeTranslateMatrix(pos_));

	// 拡縮行列: 画面の中心(カメラの中心)を基準に、zoom_ 倍にする
	const Matrix3x3 scaleMatrix = MakeScaleMatrix(Vector2(zoom_, zoom_));

	// 正射影行列: カメラが映す範囲(カメラ中心から上下左右に画面の半分)を -1〜1 に収める
	const Matrix3x3 orthoMatrix = MakeOrthographicMatrix(-halfWidth, halfHeight, halfWidth, -halfHeight);

	// ビューポート行列: -1〜1 を画面のピクセル座標に広げる
	const Matrix3x3 viewportMatrix = MakeViewportMatrix(0.0f, 0.0f, screenSize_.x, screenSize_.y);

	// ワールドのオブジェクトにはワールド行列が要らないので、ビュー → 拡縮 → 正射影 → ビューポートの順
	vpMatrix_ = Multiply(Multiply(Multiply(viewMatrix, scaleMatrix), orthoMatrix), viewportMatrix);
}