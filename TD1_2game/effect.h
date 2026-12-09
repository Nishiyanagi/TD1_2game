#pragma once
#include "Camera.h"

struct Particle {
    int graphHandle;
    int texWidth;       // 1コマあたりの幅
    int texHeight;      // 1コマあたりの高さ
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

    // --- コマアニメーション用 ---
    bool isAnimated = false;    // true なら DrawSpriteRect でコマ送り描画
    int frameCount = 1;         // 総コマ数（横並び前提）
    int frameDuration = 1;      // 1コマあたりの表示フレーム数
    int currentFrame = 0;       // 現在のコマ番号
    int frameTimer = 0;         // コマ切り替え用タイマー
    bool fadeOut = true;        // 時間経過で徐々に透明・縮小するか

    // --- 追従用 ---
    const Vector2* followTarget = nullptr; // 追従する座標のポインタ（nullptr ならその場に留まる）
    float offsetX = 0.0f;                  // 追従対象からの X オフセット
    float offsetY = 0.0f;                  // 追従対象からの Y オフセット
};

// 範囲内から上昇するパーティクルの汎用設定パラメータ
struct RisingParticleParams {
    int graphHandle = 0;
    int texWidth = 32;
    int texHeight = 32;

    float spawnPerSecond = 10.0f;

    float rangeX = 40.0f;
    float rangeY = 20.0f;

    float minSpeedY = 1.5f;
    float maxSpeedY = 3.5f;
    float minSpeedX = -0.5f;
    float maxSpeedX = 0.5f;

    float minScale = 0.4f;
    float maxScale = 0.9f;

    float initialAngle = 0.0f;
    float maxVAngle = 0.0f;
    int minLife = 30;
    int maxLife = 60;
    float damping = 0.98f;

    unsigned int color = 0xFFFFFFFF;
    mutable float spawnAccumulator = 0.0f;
};

// コマアニメーション付きエフェクトの汎用設定パラメータ
struct AnimatedParticleParams {
    int graphHandle = 0;
    int texWidth = 64;                  // 1コマの幅
    int texHeight = 64;                 // 1コマの高さ
    int frameCount = 4;                 // 総コマ数（横に並んでいる数）
    int frameDuration = 3;              // 1コマを何フレーム表示するか（例: 4コマ×3F = 12Fで再生完了）

    float spawnPerSecond = 8.0f;        // 1秒あたりの発生数

    // 発生範囲（中心座標からの ± オフセット幅）
    float rangeX = 32.0f;
    float rangeY = 32.0f;

    // 移動速度（雷などその場に出すなら 0.0f、炎など昇らせるなら Y を設定）
    float minSpeedX = 0.0f;
    float maxSpeedX = 0.0f;
    float minSpeedY = 0.0f;
    float maxSpeedY = 0.0f;
    float damping = 1.0f;

    // 大きさ・角度・色
    float minScale = 0.8f;
    float maxScale = 1.2f;
    float minAngle = 0.0f;              // 初期角度の最小値（ラジアン）
    float maxAngle = 0.0f;              // 初期角度の最大値（雷なら 0 ～ 6.28f でランダム向き）
    bool fadeOut = false;               // 雷や炎はクッキリ見せるためデフォルト false

    unsigned int color = 0xFFFFFFFF;

    // 内部計算用
    mutable float spawnAccumulator = 0.0f;
};

class Effect {
public:
    static constexpr int kMaxParticles = 256;
    static constexpr float kDeltaTime = 1.0f / 60.0f;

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

    void SpawnRisingParticles(
        float centerX,
        float centerY,
        const RisingParticleParams& params
    );

    // 指定範囲内のランダムな位置にコマアニメエフェクトを生成
    void SpawnAnimatedParticles(
        float centerX,
        float centerY,
        const AnimatedParticleParams& params,
        const Vector2* followTarget = nullptr
    );

private:
    Particle particles_[kMaxParticles] = {};
};