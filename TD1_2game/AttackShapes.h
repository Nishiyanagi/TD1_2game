#pragma once
#include "Vector2.h"
#include "Collision.h"
#include <math.h>

// 敵の攻撃の形(雲・人型の敵で共通)と、プレイヤー/ブーメランとの当たり判定

// 丸い攻撃(電気玉・誘導弾)。当たり判定は円
struct AttackCircle {
	Vector2 center;
	float radius;
};

// 回転する長方形の攻撃(単発弾・ビーム)。angle は進む向き(ラジアン。0 が右、反時計回りが正)
// size.x が進む向きの長さ、size.y が幅
struct AttackBox {
	Vector2 center;
	Vector2 size;
	float angle;
};

// 回転した長方形と、軸に平行な矩形(プレイヤーやブーメラン)の当たり判定(分離軸判定)
inline bool BoxHitsRect(const Vector2& center, const Vector2& size, float angle, const Rect& rect)
{
	const float c = cosf(angle);
	const float s = sinf(angle);
	const float hl = size.x * 0.5f;   // 進む向きの半分の長さ
	const float hw = size.y * 0.5f;   // 幅の半分

	const float rectCx = (rect.left + rect.right) * 0.5f;
	const float rectCy = (rect.top + rect.bottom) * 0.5f;
	const float rx = (rect.right - rect.left) * 0.5f;
	const float ry = (rect.top - rect.bottom) * 0.5f;

	const float dx = center.x - rectCx;
	const float dy = center.y - rectCy;

	// 軸は4本: 画面のX・Y(矩形の辺)と、長方形の進む向き・その垂直
	if (fabsf(dx) > rx + hl * fabsf(c) + hw * fabsf(s)) { return false; }
	if (fabsf(dy) > ry + hl * fabsf(s) + hw * fabsf(c)) { return false; }
	if (fabsf(dx * c + dy * s) > hl + rx * fabsf(c) + ry * fabsf(s)) { return false; }
	if (fabsf(-dx * s + dy * c) > hw + rx * fabsf(s) + ry * fabsf(c)) { return false; }
	return true;
}

// 円と矩形の当たり判定(矩形の中で円の中心に一番近い点までの距離で判定)
inline bool CircleHitsRect(const Vector2& center, float radius, const Rect& rect)
{
	const float nearestX = fminf(fmaxf(center.x, rect.left), rect.right);
	const float nearestY = fminf(fmaxf(center.y, rect.bottom), rect.top);
	const float dx = center.x - nearestX;
	const float dy = center.y - nearestY;
	return dx * dx + dy * dy <= radius * radius;
}