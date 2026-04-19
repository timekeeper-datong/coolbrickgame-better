// Game.h

#pragma once
#include "raylib.h"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map> // 引入 unordered_map 用于工厂映射
#include <functional> // 引入 function 用于存储创建器

// ================= 结构体定义 =================
struct Ball {
    Vector2 position;
    Vector2 speed;
    float radius;
    bool active; // 新增：用于标记球是否活跃
    Ball(Vector2 pos, Vector2 spd, float r);
    void Move();
    void Draw() const;
};

struct Paddle {
    Rectangle rect;
    float speed;
    Paddle(float x, float y, float w, float h, float spd);
    void Move(int screenWidth);
    void Draw() const;
};

struct Brick {
    Rectangle rect;
    Color color;
    bool active;
    Brick(float x, float y, float w, float h, Color c);
    void Draw() const;
};

// --- 新增：道具相关 ---
struct PowerUpItem {
    Vector2 position;
    char type; // 'e', 'b', 's', 'l', 'n' 分别代表不同的道具
    bool active;
    float fallSpeed; // 下落速度
    PowerUpItem(Vector2 pos, char t);
    void Move();
    void Draw() const;
};

class PowerUp {
public:
    virtual ~PowerUp() = default;
    virtual void ApplyEffect(class Game& game) = 0; // 纯虚函数
};

class ExpandPaddle : public PowerUp {
public:
    void ApplyEffect(class Game& game) override;
};

class ExtraBall : public PowerUp {
public:
    void ApplyEffect(class Game& game) override;
};

class SlowBalls : public PowerUp {
public:
    void ApplyEffect(class Game& game) override;
};

class AddLife : public PowerUp {
public:
    void ApplyEffect(class Game& game) override;
};

class AddPoints : public PowerUp {
public:
    void ApplyEffect(class Game& game) override;
};

// --- 新增：道具工厂 ---
class PowerUpFactory {
public:
    // 静态方法，根据字符类型创建对应的 PowerUp 对象
    static std::unique_ptr<PowerUp> Create(char type);
    // 注册新类型的工厂方法（可选，用于动态注册）
    static void Register(char type, std::function<std::unique_ptr<PowerUp>()> creator);
private:
    static std::unordered_map<char, std::function<std::unique_ptr<PowerUp>()>> creators;
};
// --- end of 新增 ---

// ✅ 新增：粒子结构体 —— 通用粒子系统（支持拖尾 + 碎裂）
struct Particle {
    Vector2 pos;
    Vector2 vel;
    Color color;
    float life;       // 0.0 ~ 1.0，归一化生命周期
    float maxLife;    // 总寿命（秒）
    bool active;

    Particle(Vector2 p, Vector2 v, Color c, float maxL = 0.5f)
        : pos(p), vel(v), color(c), maxLife(maxL), life(maxL), active(true) {
    }

    void Update(float dt) {
        pos.x += vel.x * dt;
        pos.y += vel.y * dt;
        life -= dt;
        if (life <= 0.0f) active = false;
    }

    void Draw() const {
        DrawCircleV(pos, 2.0f, color); // 小圆点，适合拖尾和碎裂
    }
};

// ✅ 新增：小球拖尾轨迹管理器
struct BallTrail {
    std::vector<Vector2> points; // 存储历史位置（最近 N 帧）
    int maxLength;               // 最大点数（如 10）
    Color trailColor;            // 拖尾颜色（浅色，如淡绿/淡蓝）

    BallTrail(int maxLen = 10, Color col = { 100, 200, 100, 80 })
        : maxLength(maxLen), trailColor(col) {
    }

    void AddPoint(Vector2 pos) {
        points.push_back(pos);
        if (points.size() > static_cast<size_t>(maxLength))
            points.erase(points.begin());
    }

    void Draw() const {
        if (points.size() < 2) return;
        for (size_t i = 0; i < points.size() - 1; ++i) {
            float alpha = (float)i / (points.size() - 1); // 越靠前越透明
            Color c = trailColor;
            c.a = (unsigned char)(alpha * trailColor.a);
            DrawLineV(points[i], points[i + 1], c);
        }
    }
};

struct LeaderboardEntry {
    int score;
    long long timestamp;
    // 用于排序的比较运算符
    bool operator<(const LeaderboardEntry& other) const {
        return score > other.score; // 分数高的在前
    }
};

// ================= 游戏类定义 =================
class Game {
public:
    enum class GameState { MENU, PLAYING, PAUSED, GAMEOVER, VICTORY, LEADERBOARD };

    Game();
    void Init(); // 在 Init 中注册道具
    void Update();
    void Draw();
    void Reset();

    // 为道具效果提供访问权限 (公共接口)
    std::vector<Ball>& GetBalls() { return balls; }
    Paddle& GetPaddle() { return paddle; }
    int& GetScore() { return score; }
    int& GetLives() { return lives; }

    // 新增：公共的 getter/setter 方法，用于道具效果类
    float GetPaddleOriginalWidth() const { return paddleOriginalWidth; }
    void SetPaddleOriginalWidth(float w) { paddleOriginalWidth = w; }
    bool IsPaddleModified() const { return isPaddleModified; }
    void SetPaddleModified(bool m) { isPaddleModified = m; }
    float GetPaddleModifyTimer() const { return paddleModifyTimer; }
    void SetPaddleModifyTimer(float t) { paddleModifyTimer = t; }

    bool IsSlowBallsActive() const { return slowBallsActive; }
    void SetSlowBallsActive(bool s) { slowBallsActive = s; }
    float GetSlowBallsTimer() const { return slowBallsTimer; }
    void SetSlowBallsTimer(float t) { slowBallsTimer = t; }

private:
    int screenWidth;
    int screenHeight;
    GameState currentState;
    int score;
    int lives;
    Ball ball; // 原始球
    std::vector<Ball> balls; // 包含原始球和额外球
    Paddle paddle;
    std::vector<Brick> bricks;
    std::vector<LeaderboardEntry> leaderboard;

    // --- 新增：道具相关 ---
    std::vector<PowerUpItem> powerUps;
    // 用于存储临时状态
    float paddleOriginalWidth; // 记录挡板原始宽度
    bool isPaddleModified = false; // 挡板是否被修改过
    float paddleModifyTimer = 0.0f; // 挡板修改计时器
    bool slowBallsActive = false; // 球是否被减速
    float slowBallsTimer = 0.0f; // 减速计时器
    // --- end of 新增 ---

    // ✅ 新增：粒子系统 & 拖尾系统
    std::vector<Particle> particles;   // 碎裂粒子 + 其他临时粒子
    std::vector<BallTrail> ballTrails; // 每个小球对应一个拖尾轨迹

    void UpdateMenu();
    void UpdatePlaying();
    void UpdatePaused();
    void UpdateGameover();
    void UpdateVictory();
    void UpdateLeaderboard();
    void CheckCollision();
    void CheckPowerUpCollision();
    void AddScoreToLeaderboard();

    // ✅ 新增：粒子与拖尾辅助函数
    void SpawnParticle(Vector2 pos, Vector2 vel, Color color, float maxLife = 0.5f);
    void SpawnBrickShatterParticles(const Rectangle& brickRect, Color brickColor);
    void UpdateParticles(float dt);
    void DrawParticles() const;
    void UpdateBallTrails(); // 在 UpdatePlaying 中调用
    void DrawBallTrails() const; // 在 Draw 中调用
};

// ================= 全局变量和函数声明 (关键修复) =================

// 声明全局变量，告诉编译器这些变量在 Game.cpp 中定义
extern int g_windowWidth;
extern int g_windowHeight;
extern std::string g_windowTitle;
extern float g_ballRadius;

// 声明全局函数
void LoadConfig();