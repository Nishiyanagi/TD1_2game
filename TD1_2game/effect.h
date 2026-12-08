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
    float damping;      // 速度の減衰率
    float scale;
    float angle;
    float vAngle;
    int timer;
    int maxTimer;
    unsigned int color;
    bool isActive;
};

// 範囲内から上昇するパーティクルの汎用設定パラメータ
struct RisingParticleParams {
    int graphHandle = 0;
    int texWidth = 32;
    int texHeight = 32;

    float spawnPerSecond = 10.0f;       // 1秒あたりに発生するパーティクル数（小数も指定可）

    // 発生範囲（中心座標からの ± オフセット幅）
    float rangeX = 40.0f;               // X方向の広がり（-rangeX ～ +rangeX）
    float rangeY = 20.0f;               // Y方向の広がり（-rangeY ～ +rangeY）

    // 上昇速度の範囲
    float minSpeedY = 1.5f;
    float maxSpeedY = 3.5f;

    // 横揺れ（X方向速度）の範囲
    float minSpeedX = -0.5f;
    float maxSpeedX = 0.5f;

    // 大きさ（スケール）の範囲
    float minScale = 0.4f;
    float maxScale = 0.9f;

    // 回転・寿命・減衰
    float initialAngle = 0.0f;          // 初期角度（ラジアン）
    float maxVAngle = 0.0f;             // 回転速度の最大幅（0.0f なら回転しない）
    int minLife = 30;                   // 最短生存フレーム
    int maxLife = 60;                   // 最長生存フレーム
    float damping = 0.98f;              // 減衰率（1.0f で減速なし、0.98f でゆるやかに減速）

    unsigned int color = 0xFFFFFFFF;    // 色（RGBA）

    // 内部計算用（1フレーム未満の端数を蓄積するカウンター）
    mutable float spawnAccumulator = 0.0f;
};

class Effect {
public:
    static constexpr int kMaxParticles = 256;
    static constexpr float kDeltaTime = 1.0f / 60.0f; // 60FPS基準の1フレーム時間

    void Initialize();
    void Update();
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

    // 毎フレーム呼び出すことで、params.spawnPerSecond に応じたペースで生成する
    void SpawnRisingParticles(
        float centerX,
        float centerY,
        const RisingParticleParams& params
    );

private:
    Particle particles_[kMaxParticles] = {};
};