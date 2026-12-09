#include "Effect.h"
#include <Novice.h>
#include <cmath>
#include <cstdlib>

namespace {
    float RandomFloat(float minVal, float maxVal) {
        if (minVal >= maxVal) return minVal;
        float t = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        return minVal + t * (maxVal - minVal);
    }
}

void Effect::Initialize() {
    for (int i = 0; i < kMaxParticles; i++) {
        particles_[i].isActive = false;
    }
}

void Effect::SpawnHitParticles(
    int graphHandle,
    float worldX,
    float worldY,
    int texWidth,
    int texHeight,
    int count,
    unsigned int color
) {
    int spawned = 0;
    for (int i = 0; i < kMaxParticles; i++) {
        if (!particles_[i].isActive) {
            particles_[i].isActive = true;
            particles_[i].isAnimated = false;
            particles_[i].fadeOut = true;
            particles_[i].followTarget = nullptr; // 追従なし
            particles_[i].graphHandle = graphHandle;
            particles_[i].texWidth = texWidth;
            particles_[i].texHeight = texHeight;
            particles_[i].x = worldX;
            particles_[i].y = worldY;

            float moveAngle = (static_cast<float>(rand() % 360)) * (3.14159265f / 180.0f);
            float speed = 3.0f + static_cast<float>(rand() % 70) * 0.1f;

            particles_[i].vx = std::cosf(moveAngle) * speed;
            particles_[i].vy = std::sinf(moveAngle) * speed;
            particles_[i].damping = 0.92f;

            particles_[i].scale = 0.5f + static_cast<float>(rand() % 50) * 0.01f;
            particles_[i].angle = moveAngle;
            particles_[i].vAngle = (static_cast<float>(rand() % 20 - 10)) * 0.02f;
            particles_[i].maxTimer = 15 + (rand() % 15);
            particles_[i].timer = particles_[i].maxTimer;
            particles_[i].color = color;

            spawned++;
            if (spawned >= count) {
                break;
            }
        }
    }
}

void Effect::SpawnRisingParticles(
    float centerX,
    float centerY,
    const RisingParticleParams& params
) {
    if (params.spawnPerSecond <= 0.0f) return;

    params.spawnAccumulator += params.spawnPerSecond * kDeltaTime;
    int spawnCount = static_cast<int>(params.spawnAccumulator);
    if (spawnCount <= 0) {
        return;
    }
    params.spawnAccumulator -= static_cast<float>(spawnCount);

    int spawned = 0;
    for (int i = 0; i < kMaxParticles; i++) {
        if (!particles_[i].isActive) {
            particles_[i].isActive = true;
            particles_[i].isAnimated = false;
            particles_[i].fadeOut = true;
            particles_[i].followTarget = nullptr; // 追従なし
            particles_[i].graphHandle = params.graphHandle;
            particles_[i].texWidth = params.texWidth;
            particles_[i].texHeight = params.texHeight;

            particles_[i].x = centerX + RandomFloat(-params.rangeX, params.rangeX);
            particles_[i].y = centerY + RandomFloat(-params.rangeY, params.rangeY);

            particles_[i].vx = RandomFloat(params.minSpeedX, params.maxSpeedX);
            particles_[i].vy = RandomFloat(params.minSpeedY, params.maxSpeedY);
            particles_[i].damping = params.damping;

            particles_[i].scale = RandomFloat(params.minScale, params.maxScale);
            particles_[i].angle = params.initialAngle;
            particles_[i].vAngle = RandomFloat(-params.maxVAngle, params.maxVAngle);

            int lifeRange = params.maxLife - params.minLife;
            particles_[i].maxTimer = params.minLife + (lifeRange > 0 ? (rand() % (lifeRange + 1)) : 0);
            particles_[i].timer = particles_[i].maxTimer;
            particles_[i].color = params.color;

            spawned++;
            if (spawned >= spawnCount) {
                break;
            }
        }
    }
}

void Effect::SpawnAnimatedParticles(
    float centerX,
    float centerY,
    const AnimatedParticleParams& params,
    const Vector2* followTarget
) {
    if (params.spawnPerSecond <= 0.0f) return;

    params.spawnAccumulator += params.spawnPerSecond * kDeltaTime;
    int spawnCount = static_cast<int>(params.spawnAccumulator);
    if (spawnCount <= 0) {
        return;
    }
    params.spawnAccumulator -= static_cast<float>(spawnCount);

    int spawned = 0;
    for (int i = 0; i < kMaxParticles; i++) {
        if (!particles_[i].isActive) {
            particles_[i].isActive = true;
            particles_[i].isAnimated = true;
            particles_[i].graphHandle = params.graphHandle;
            particles_[i].texWidth = params.texWidth;
            particles_[i].texHeight = params.texHeight;

            particles_[i].frameCount = (params.frameCount > 0) ? params.frameCount : 1;
            particles_[i].frameDuration = (params.frameDuration > 0) ? params.frameDuration : 1;
            particles_[i].currentFrame = 0;
            particles_[i].frameTimer = 0;
            particles_[i].maxTimer = particles_[i].frameCount * particles_[i].frameDuration;
            particles_[i].timer = particles_[i].maxTimer;

            // 中心からのランダムなズレを計算
            particles_[i].offsetX = RandomFloat(-params.rangeX, params.rangeX);
            particles_[i].offsetY = RandomFloat(-params.rangeY, params.rangeY);
            particles_[i].followTarget = followTarget;

            if (followTarget != nullptr) {
                particles_[i].x = followTarget->x + particles_[i].offsetX;
                particles_[i].y = followTarget->y + particles_[i].offsetY;
            }
            else {
                particles_[i].x = centerX + particles_[i].offsetX;
                particles_[i].y = centerY + particles_[i].offsetY;
            }

            particles_[i].vx = RandomFloat(params.minSpeedX, params.maxSpeedX);
            particles_[i].vy = RandomFloat(params.minSpeedY, params.maxSpeedY);
            particles_[i].damping = params.damping;

            particles_[i].scale = RandomFloat(params.minScale, params.maxScale);
            particles_[i].angle = RandomFloat(params.minAngle, params.maxAngle);
            particles_[i].vAngle = 0.0f;
            particles_[i].fadeOut = params.fadeOut;
            particles_[i].color = params.color;

            spawned++;
            if (spawned >= spawnCount) {
                break;
            }
        }
    }
}

void Effect::Update() {
    for (int i = 0; i < kMaxParticles; i++) {
        if (!particles_[i].isActive) continue;

        if (particles_[i].followTarget != nullptr) {
            // 追従対象がいる場合は、対象からの相対位置を更新して座標を合わせる
            particles_[i].offsetX += particles_[i].vx;
            particles_[i].offsetY += particles_[i].vy;
            particles_[i].x = particles_[i].followTarget->x + particles_[i].offsetX;
            particles_[i].y = particles_[i].followTarget->y + particles_[i].offsetY;
        }
        else {
            particles_[i].x += particles_[i].vx;
            particles_[i].y += particles_[i].vy;
        }

        particles_[i].angle += particles_[i].vAngle;

        particles_[i].vx *= particles_[i].damping;
        particles_[i].vy *= particles_[i].damping;

        if (particles_[i].isAnimated) {
            particles_[i].frameTimer++;
            if (particles_[i].frameTimer >= particles_[i].frameDuration) {
                particles_[i].frameTimer = 0;
                particles_[i].currentFrame++;
                if (particles_[i].currentFrame >= particles_[i].frameCount) {
                    particles_[i].currentFrame = particles_[i].frameCount - 1;
                }
            }
        }

        particles_[i].timer--;
        if (particles_[i].timer <= 0) {
            particles_[i].isActive = false;
        }
    }
}


void Effect::Draw(const Camera& camera) const {
    const float zoom = camera.Zoom();

    for (int i = 0; i < kMaxParticles; i++) {
        if (!particles_[i].isActive) continue;

        float ratio = static_cast<float>(particles_[i].timer) / static_cast<float>(particles_[i].maxTimer);

        float currentScale = particles_[i].fadeOut
            ? (particles_[i].scale * ratio * zoom)
            : (particles_[i].scale * zoom);

        unsigned int drawColor = particles_[i].color;
        if (particles_[i].fadeOut) {
            unsigned int baseAlpha = particles_[i].color & 0xFF;
            unsigned int alpha = static_cast<unsigned int>(static_cast<float>(baseAlpha) * ratio);
            drawColor = (particles_[i].color & 0xFFFFFF00) | alpha;
        }

        const Vector2 screenPos = camera.WorldToScreen({ particles_[i].x, particles_[i].y });

        if (particles_[i].isAnimated) {
            // スクリーン座標上で回転させた四隅を計算して DrawQuad で描画
            const float hw = (particles_[i].texWidth * currentScale) * 0.5f;
            const float hh = (particles_[i].texHeight * currentScale) * 0.5f;
            const float c = std::cosf(particles_[i].angle);
            const float s = std::sinf(particles_[i].angle);

            const int ltX = static_cast<int>(screenPos.x + (-hw * c - -hh * s));
            const int ltY = static_cast<int>(screenPos.y + (-hw * s + -hh * c));
            const int rtX = static_cast<int>(screenPos.x + (hw * c - -hh * s));
            const int rtY = static_cast<int>(screenPos.y + (hw * s + -hh * c));
            const int lbX = static_cast<int>(screenPos.x + (-hw * c - hh * s));
            const int lbY = static_cast<int>(screenPos.y + (-hw * s + hh * c));
            const int rbX = static_cast<int>(screenPos.x + (hw * c - hh * s));
            const int rbY = static_cast<int>(screenPos.y + (hw * s + hh * c));

            const int srcX = particles_[i].currentFrame * particles_[i].texWidth;

            Novice::DrawQuad(
                ltX, ltY,
                rtX, rtY,
                lbX, lbY,
                rbX, rbY,
                srcX, 0,
                particles_[i].texWidth,
                particles_[i].texHeight,
                particles_[i].graphHandle,
                drawColor
            );
        }
        else {
            float drawX = screenPos.x - (particles_[i].texWidth * currentScale) * 0.5f;
            float drawY = screenPos.y - (particles_[i].texHeight * currentScale) * 0.5f;

            Novice::DrawSprite(
                static_cast<int>(drawX),
                static_cast<int>(drawY),
                particles_[i].graphHandle,
                currentScale,
                currentScale,
                particles_[i].angle,
                drawColor
            );
        }
    }
}