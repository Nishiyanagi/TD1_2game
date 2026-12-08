#include "Effect.h"
#include <Novice.h>
#include <cmath>
#include <cstdlib>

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
            particles_[i].graphHandle = graphHandle;
            particles_[i].texWidth = texWidth;
            particles_[i].texHeight = texHeight;
            particles_[i].x = worldX;
            particles_[i].y = worldY;

            float moveAngle = (static_cast<float>(rand() % 360)) * (3.14159265f / 180.0f);
            float speed = 3.0f + static_cast<float>(rand() % 70) * 0.1f;

            particles_[i].vx = std::cosf(moveAngle) * speed;
            particles_[i].vy = std::sinf(moveAngle) * speed;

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

void Effect::Update() {
    for (int i = 0; i < kMaxParticles; i++) {
        if (!particles_[i].isActive) continue;

        particles_[i].x += particles_[i].vx;
        particles_[i].y += particles_[i].vy;
        particles_[i].angle += particles_[i].vAngle;

        particles_[i].vx *= 0.92f;
        particles_[i].vy *= 0.92f;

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
        float currentScale = particles_[i].scale * ratio * zoom;

        unsigned int alpha = static_cast<unsigned int>(255.0f * ratio);
        unsigned int drawColor = (particles_[i].color & 0xFFFFFF00) | alpha;

        // プロジェクトのカメラ変換をそのまま使う
        const Vector2 screenPos = camera.WorldToScreen({ particles_[i].x, particles_[i].y });

        // 画像の中心が screenPos に来るように左上座標を計算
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