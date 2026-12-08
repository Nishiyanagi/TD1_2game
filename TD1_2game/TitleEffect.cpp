#include "TitleEffect.h"
#include "Camera.h"
#include "Random.h"
#include <Novice.h>
#include <math.h>

namespace {
	constexpr float kPi = 3.14159265f;
	constexpr int kSettledFrames = 1000000;   // 光ったまま戻ってきたときの「光ってからの経過」(すべての演出が終わった状態)
	constexpr int kLightImageSize = 512;      // 光の画像の大きさ

	float Clamp01(float v)
	{
		if (v < 0.0f) { return 0.0f; }
		if (v > 1.0f) { return 1.0f; }
		return v;
	}

	// 0 → 1 をなめらかに(出だしと終わりがゆるやか)
	float Smooth(float t)
	{
		t = Clamp01(t);
		return t * t * (3.0f - 2.0f * t);
	}

	int Lerp(int a, int b, float t)
	{
		return a + static_cast<int>(static_cast<float>(b - a) * t);
	}

	unsigned int LerpColor(unsigned int from, unsigned int to, float t)
	{
		unsigned int result = 0;
		for (int shift = 24; shift >= 0; shift -= 8) {
			const int a = static_cast<int>((from >> shift) & 0xFF);
			const int b = static_cast<int>((to >> shift) & 0xFF);
			result |= static_cast<unsigned int>(Lerp(a, b, t)) << shift;
		}
		return result;
	}

	// 加算合成で描く間だけ使う(終わると、ふつうの合成に戻す)
	struct AddBlendScope {
		AddBlendScope() { Novice::SetBlendMode(kBlendModeAdd); }
		~AddBlendScope() { Novice::SetBlendMode(kBlendModeNormal); }
	};
}

void TitleEffect::Init(int logoTexture, int thunderTexture, int lightTexture, int plugTexture, int plugImageWidth, int plugImageHeight)
{
	logoTexture_ = logoTexture;
	thunderTexture_ = thunderTexture;
	lightTexture_ = lightTexture;
	plugTexture_ = plugTexture;
	plugImageWidth_ = plugImageWidth;
	plugImageHeight_ = plugImageHeight;
	Reset(false);
}

void TitleEffect::Reset(bool keepLit)
{
	thunders_.clear();
	isLit_ = keepLit;
	litFrames_ = keepLit ? kSettledFrames : 0;
	spawnTimer_ = Random::Range(kIdleSpawnMinFrames, kIdleSpawnMaxFrames);
	plugFlickerTimer_ = 0;
	plugFlicker_ = 1.0f;
	totalFrames_ = 0;
}

void TitleEffect::LightUp()
{
	if (isLit_) { return; }
	isLit_ = true;
	litFrames_ = 0;
	spawnTimer_ = Random::Range(kIdleSpawnMinFrames, kIdleSpawnMaxFrames);

	// 光った瞬間に、まとめて出す(少しずつ時間をずらす)
	for (int i = 0; i < kBurstCount; ++i) {
		SpawnThunder(Random::Range(0, kBurstDelayFrames));
	}
}

void TitleEffect::SpawnThunder(int delay)
{
	if (static_cast<int>(thunders_.size()) >= kThunderMax) { return; }

	// ロゴの中心の楕円の中のランダムな点から出す(√ をかけて、面積に対して均等にする)
	const float r = sqrtf(Random::RangeF(0.0f, 1.0f));
	const float t = Random::RangeF(0.0f, 2.0f * kPi);
	const float dx = cosf(t) * r * kLogoWidth * 0.5f * kSpawnAreaRatio;
	const float dy = sinf(t) * r * kLogoHeight * 0.5f * kSpawnAreaRatio;

	Thunder thunder{};
	thunder.center = { kLogoCenterX + dx, kLogoCenterY + dy };

	// 中心から見て外向きの角度に、ばらつきを足す
	const float outward = (r < 0.05f) ? Random::RangeF(0.0f, 2.0f * kPi) : atan2f(dy, dx);
	thunder.angle = outward + Random::RangeF(-kThunderAngleNoise, kThunderAngleNoise);
	thunder.drift = { cosf(outward) * kThunderDrift, sinf(outward) * kThunderDrift };
	thunder.scale = Random::RangeF(kThunderMinScale, kThunderMaxScale);
	thunder.delay = delay;
	thunder.age = 0;
	thunder.life = kThunderFrameCount * kThunderTickFrames * Random::Range(kThunderMinLoops, kThunderMaxLoops);
	thunders_.push_back(thunder);
}

void TitleEffect::Update()
{
	++totalFrames_;

	// 発電機の光のちらつき(数フレームごとに明るさを変える)
	if (--plugFlickerTimer_ <= 0) {
		plugFlickerTimer_ = Random::Range(2, 5);
		plugFlicker_ = Random::RangeF(0.7f, 1.0f);
	}

	if (!isLit_) { return; }
	if (litFrames_ < kSettledFrames) { ++litFrames_; }

	// 雷を進める
	for (size_t i = 0; i < thunders_.size();) {
		Thunder& th = thunders_[i];
		if (th.delay > 0) {
			--th.delay;
			++i;
			continue;
		}
		++th.age;
		th.center.x += th.drift.x;
		th.center.y += th.drift.y;
		if (th.age >= th.life) {
			thunders_[i] = thunders_.back();
			thunders_.pop_back();
		}
		else {
			++i;
		}
	}

	// 光ったあとも、時々出す
	if (--spawnTimer_ <= 0) {
		spawnTimer_ = Random::Range(kIdleSpawnMinFrames, kIdleSpawnMaxFrames);
		const int count = Random::Range(kIdleSpawnMinCount, kIdleSpawnMaxCount);
		for (int i = 0; i < count; ++i) { SpawnThunder(0); }
	}
}

int TitleEffect::MenuAlpha() const
{
	if (!IsMenuReady()) { return 0; }
	const float t = static_cast<float>(litFrames_ - kMenuDelayFrames) / static_cast<float>(kMenuFadeFrames);
	return static_cast<int>(255.0f * Clamp01(t));
}

Rect TitleEffect::LogoRect() const
{
	return { kLogoCenterX - kLogoWidth * 0.5f, kLogoCenterX + kLogoWidth * 0.5f,
		kLogoCenterY + kLogoHeight * 0.5f, kLogoCenterY - kLogoHeight * 0.5f };
}

Rect TitleEffect::PlugRect() const
{
	// 地面(Y=0)に置く（高さは kPlugHeight）
	return { kPlugCenterX - kPlugWidth * 0.5f, kPlugCenterX + kPlugWidth * 0.5f, kPlugHeight, 0.0f };
}

unsigned int TitleEffect::ActorTint() const
{
	if (!isLit_) { return kActorTintUnlit; }
	return LerpColor(kActorTintUnlit, 0xFFFFFFFF, Smooth(static_cast<float>(litFrames_) / kDarkFadeFrames));
}

// ------------------------------------------------------------
// 描画
// ------------------------------------------------------------

void TitleEffect::DrawPlug(const Camera& camera) const
{
	const Rect r = PlugRect();
	const Vector2 lt = camera.WorldToScreen({ r.left, r.top });
	const Vector2 rt = camera.WorldToScreen({ r.right, r.top });
	const Vector2 lb = camera.WorldToScreen({ r.left, r.bottom });
	const Vector2 rb = camera.WorldToScreen({ r.right, r.bottom });
	Novice::DrawQuad(
		static_cast<int>(lt.x), static_cast<int>(lt.y), static_cast<int>(rt.x), static_cast<int>(rt.y),
		static_cast<int>(lb.x), static_cast<int>(lb.y), static_cast<int>(rb.x), static_cast<int>(rb.y),
		0, 0, plugImageWidth_, plugImageHeight_, plugTexture_, 0xFFFFFFFF);
}

void TitleEffect::DrawDarkness() const
{
	int alpha = kDarkAlphaUnlit;
	if (isLit_) {
		alpha = Lerp(kDarkAlphaUnlit, kDarkAlphaLit, Smooth(static_cast<float>(litFrames_) / kDarkFadeFrames));
	}
	Novice::DrawBox(0, 0, kScreenWidth, kScreenHeight, 0.0f, 0x00000000u | static_cast<unsigned int>(alpha), kFillModeSolid);
}

void TitleEffect::DrawThunders(const Camera& camera) const
{
	if (!isLit_) { return; }

	AddBlendScope add;
	const float half = kThunderFrameSize * 0.5f;

	for (const Thunder& th : thunders_) {
		if (th.delay > 0) { continue; }

		const int frame = (th.age / kThunderTickFrames) % kThunderFrameCount;   // 4コマをアニメーション
		const int remain = th.life - th.age;
		const float fade = (remain >= kThunderFadeFrames) ? 1.0f : static_cast<float>(remain) / kThunderFadeFrames;
		const unsigned int color = 0xFFFFFF00u | static_cast<unsigned int>(255.0f * Clamp01(fade));

		// 中心のまわりに回した、四隅(左上・右上・左下・右下)
		const float c = cosf(th.angle) * half * th.scale;
		const float s = sinf(th.angle) * half * th.scale;
		const Vector2 lt = camera.WorldToScreen({ th.center.x - c - s, th.center.y - s + c });
		const Vector2 rt = camera.WorldToScreen({ th.center.x + c - s, th.center.y + s + c });
		const Vector2 lb = camera.WorldToScreen({ th.center.x - c + s, th.center.y - s - c });
		const Vector2 rb = camera.WorldToScreen({ th.center.x + c + s, th.center.y + s - c });

		Novice::DrawQuad(
			static_cast<int>(lt.x), static_cast<int>(lt.y), static_cast<int>(rt.x), static_cast<int>(rt.y),
			static_cast<int>(lb.x), static_cast<int>(lb.y), static_cast<int>(rb.x), static_cast<int>(rb.y),
			frame * kThunderFrameSize, 0, kThunderFrameSize, kThunderFrameSize, thunderTexture_, color);
	}
}

void TitleEffect::DrawLogo(const Camera& camera) const
{
	// 0xRRGGBBAA 形式の色を作る
	const unsigned int unlitColor = 0xFFFFFF00u | static_cast<unsigned int>(kLogoUnlitAlpha);
	const unsigned int litColor = (logoLitColor_ << 8) | static_cast<unsigned int>(kLogoLitAlpha);

	unsigned int color = unlitColor;
	if (isLit_) {
		const float t = Smooth(static_cast<float>(litFrames_) / kLogoFadeFrames);
		color = LerpColor(unlitColor, litColor, t);
	}

	const Rect r = LogoRect();
	const Vector2 lt = camera.WorldToScreen({ r.left, r.top });
	const Vector2 rt = camera.WorldToScreen({ r.right, r.top });
	const Vector2 lb = camera.WorldToScreen({ r.left, r.bottom });
	const Vector2 rb = camera.WorldToScreen({ r.right, r.bottom });
	Novice::DrawQuad(
		static_cast<int>(lt.x), static_cast<int>(lt.y), static_cast<int>(rt.x), static_cast<int>(rt.y),
		static_cast<int>(lb.x), static_cast<int>(lb.y), static_cast<int>(rb.x), static_cast<int>(rb.y),
		0, 0, static_cast<int>(kLogoWidth), static_cast<int>(kLogoHeight), logoTexture_,
		color);
}

void TitleEffect::DrawGlow(const Camera& camera, const Vector2& worldCenter, float radius, unsigned int rgb, int alpha) const
{
	if (alpha <= 0 || radius <= 0.0f) { return; }
	if (alpha > 255) { alpha = 255; }
	const Vector2 s = camera.WorldToScreen(worldCenter);
	const int l = static_cast<int>(s.x - radius);
	const int r = static_cast<int>(s.x + radius);
	const int t = static_cast<int>(s.y - radius);
	const int b = static_cast<int>(s.y + radius);
	Novice::DrawQuad(l, t, r, t, l, b, r, b, 0, 0, kLightImageSize, kLightImageSize, lightTexture_,
		((rgb & 0xFFFFFFu) << 8) | static_cast<unsigned int>(alpha));
}

void TitleEffect::DrawLights(const Camera& camera, const Vector2& playerCenter, const Vector2& weaponCenter, bool hasWeapon, bool weaponCharged) const
{
	{
		AddBlendScope add;

		// 発電機: 常にバチバチ光る（画像の上から20pxの位置を中心に）
		const Rect plug = PlugRect();
		const Vector2 plugGlowCenter = { (plug.left + plug.right) * 0.5f, plug.top - kPlugGlowOffsetFromTop };
		DrawGlow(camera, plugGlowCenter, kPlugGlowRadius * plugFlicker_, 0xFFE060, static_cast<int>(kPlugGlowAlpha * plugFlicker_));
		
		// プレイヤーの足元: 暗い部屋でも、うっすら見えるように(光ったあとは部屋が明るいので、いらない)
		if (!isLit_) {
			DrawGlow(camera, playerCenter, 150.0f, 0xA0B0D0, 70);
		}

		// 帯電したブーメラン
		if (hasWeapon && weaponCharged) {
			const float pulse = 1.0f + 0.12f * sinf(static_cast<float>(totalFrames_) * 0.5f);
			DrawGlow(camera, weaponCenter, kChargedGlowRadius * pulse, kChargedGlowColor, kChargedGlowAlpha);
		}

		// ロゴ: 光った瞬間から、ぐんと広がって周りを照らす
		if (isLit_) {
			const float grow = Smooth(static_cast<float>(litFrames_) / kLogoGlowGrowFrames);
			const float pulse = 1.0f + 0.04f * sinf(static_cast<float>(totalFrames_) * 0.08f);
			const Vector2 logoCenter = { kLogoCenterX, kLogoCenterY };
			DrawGlow(camera, logoCenter, kLogoWideGlowRadius * grow * pulse, kLogoGlowColor, kLogoWideGlowAlpha);
			DrawGlow(camera, logoCenter, kLogoGlowRadius * grow * pulse, kLogoGlowColor, kLogoGlowAlpha);
		}
	}

	// 光った瞬間のフラッシュ(画面全体が白くなって、すっと消える)
	if (isLit_ && litFrames_ < kFlashFrames) {
		const float t = static_cast<float>(litFrames_) / static_cast<float>(kFlashFrames);
		const int alpha = static_cast<int>(static_cast<float>(kFlashAlpha) * (1.0f - t) * (1.0f - t));
		AddBlendScope add;
		Novice::DrawBox(0, 0, kScreenWidth, kScreenHeight, 0.0f, 0xFFFFFF00u | static_cast<unsigned int>(alpha), kFillModeSolid);
	}
}