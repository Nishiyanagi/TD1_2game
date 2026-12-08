#pragma once
#include "Camera.h"

struct Particle {
    int graphHandle;
    int texWidth;
    int texHeight;
    float x;            // ワールド座標 X
    float y;            // ワールド座標 Y
    float vx;
    float vy;
    float scale;
    float angle;
    float vAngle;
    int timer;
    int maxTimer;
    unsigned int color;
    bool isActive;
};

class Effect {
public:
    static constexpr int kMaxParticles = 256;

    void Initialize();
    void Update();

    // カメラをそのまま渡して WorldToScreen と Zoom を使う
    void Draw(const Camera& camera) const;

    void SpawnHitParticles(
        int graphHandle,
        float worldX,
        float worldY,
        int texWidth = 32,
        int texHeight = 32,
        int count = 20,
        unsigned int color = 0xFFFFFFFF
    );

private:
    Particle particles_[kMaxParticles] = {};
};