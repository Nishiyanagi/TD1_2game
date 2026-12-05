#include "effect.h"
#include "Vector2.h"

Effect::Effect(Vector2 pos, Vector2 size, int graphHandle)
	:pos_{pos},
	size_{size},
	graphHandle_{ graphHandle }
{
}
bool Effect::ChangeActive(bool changeActive)
{
	if (changeActive)
	{
		return true;
	}
	else
	{
		return false;
	}
}
