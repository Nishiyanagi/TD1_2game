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
    float damping;      // 速度の減衰率（1.0f で等速、0.92f で急減速）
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
    int count = 15;                     // 生成数

    // 発生範囲（中心座標からの ± オフセット幅）
    float rangeX = 40.0f;               // X方向の広がり（-rangeX ～ +rangeX）
    float rangeY = 20.0f;               // Y方向の広がり（-rangeY ～ +rangeY）

    // 上昇速度の範囲（※ワールド座標で上方向がプラスの場合は正の値、下方向がプラスなら負の値を指定）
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

    // 指定範囲内のランダムな位置から上昇するパーティクルを生成
    void SpawnRisingParticles(
        float centerX,
        float centerY,
        const RisingParticleParams& params
    );

private:
    Particle particles_[kMaxParticles] = {};
};