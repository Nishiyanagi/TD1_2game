#pragma once
#include "Vector2.h"

class Effect
{
public:
	Effect(Vector2 pos, Vector2 size, int graphHandle);

	Vector2 Pos() const { return pos_; }
	Vector2 Size() const { return size_; }
	bool IsActive() const { return isActive_; }
	int GraphHandle() const { return graphHandle_; }

	bool ChangeActive(bool changeActive);
private:
	Vector2 pos_{};
	Vector2 size_{};
	bool isActive_ = false;

	int graphHandle_{};
};