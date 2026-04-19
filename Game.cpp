// Game.cpp

#include "Game.h"
#include "raylib.h"
#include <iostream>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <random>
#include <ctime>
#include <cmath>

// 假设这些全局变量在这里定义（如果不在别的地方定义）
int g_windowWidth = 800;
int g_windowHeight = 600;
std::string g_windowTitle = "Breakout";
float g_ballRadius = 10.0f;

// 配置加载函数
void LoadConfig() {
    // 简单示例：从 config.txt 加载配置
    std::ifstream file("config.txt");
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string key;
            if (std::getline(iss, key, '=')) {
                std::string value;
                if (std::getline(iss, value)) {
                    if (key == "windowWidth") g_windowWidth = std::stoi(value);
                    else if (key == "windowHeight") g_windowHeight = std::stoi(value);
                    else if (key == "windowTitle") g_windowTitle = value;
                    else if (key == "ballRadius") g_ballRadius = std::stof(value);
                }
            }
        }
        file.close();
    }
}

// ================= 结构体实现 =================

Ball::Ball(Vector2 pos, Vector2 spd, float r) : position(pos), speed(spd), radius(r), active(true) {}

void Ball::Move() {
    position.x += speed.x * GetFrameTime();
    position.y += speed.y * GetFrameTime();

    // 碰撞左右边界
    if (position.x < radius || position.x > g_windowWidth - radius) {
        speed.x *= -1;
        // 防止穿墙
        position.x = std::max(radius, std::min(position.x, g_windowWidth - radius));
    }
    // 碰撞上边界
    if (position.y < radius) {
        speed.y *= -1;
        position.y = radius;
    }
}

void Ball::Draw() const {
    if (active) {
        DrawCircleV(position, radius, RED); // ✅ 改为红色
    }
}

Paddle::Paddle(float x, float y, float w, float h, float spd) : speed(spd) {
    rect.x = x;
    rect.y = y;
    rect.width = w;
    rect.height = h;
}

void Paddle::Move(int screenWidth) {
    if (IsKeyDown(KEY_LEFT) && rect.x > 0) rect.x -= speed * GetFrameTime();
    if (IsKeyDown(KEY_RIGHT) && rect.x + rect.width < screenWidth) rect.x += speed * GetFrameTime();
}

void Paddle::Draw() const {
    DrawRectangleRec(rect, BLUE); // ✅ 改为蓝色
}

Brick::Brick(float x, float y, float w, float h, Color c) : color(c), active(true) {
    rect.x = x;
    rect.y = y;
    rect.width = w;
    rect.height = h;
}

void Brick::Draw() const {
    if (active) {
        DrawRectangleRec(rect, color);
        DrawRectangleLinesEx(rect, 2, BLACK);
    }
}

// --- 新增：道具相关实现 ---
PowerUpItem::PowerUpItem(Vector2 pos, char t) : position(pos), type(t), active(true), fallSpeed(100.0f) {} // 降低下降速度

void PowerUpItem::Move() {
    if (active) {
        position.y += fallSpeed * GetFrameTime();
    }
}

void PowerUpItem::Draw() const {
    if (active) {
        Rectangle rect = { position.x - 10, position.y - 10, 20, 20 }; // ✅ 改为方块
        switch (type) {
        case 'e': DrawRectangleRec(rect, BLUE); break;      // 蓝色块 - 加长挡板
        case 'b': DrawRectangleRec(rect, RED); break;       // 红色块 - 额外球
        case 's': DrawRectangleRec(rect, PURPLE); break;    // 紫色块 - 减速球
        case 'l': DrawRectangleRec(rect, GOLD); break;      // 金色块 - 加分
        case 'n': DrawRectangleRec(rect, GREEN); break;     // 绿色块 - 加生命
        }
        DrawRectangleLinesEx(rect, 1, BLACK); // 添加黑色边框
    }
}

void ExpandPaddle::ApplyEffect(Game& game) {
    auto& paddle = game.GetPaddle();
    if (!game.IsPaddleModified()) { // 不可叠加
        paddle.rect.width += 40.0f;
        game.SetPaddleModified(true);
        game.SetPaddleOriginalWidth(paddle.rect.width - 40.0f);
        game.SetPaddleModifyTimer(5.0f); // 5秒后恢复
    }
}

void ExtraBall::ApplyEffect(Game& game) {
    auto& balls = game.GetBalls();
    if (!balls.empty()) {
        Ball& original = balls[0];
        balls.emplace_back(original.position, Vector2{ -original.speed.x, -original.speed.y }, original.radius);
    }
}

void SlowBalls::ApplyEffect(Game& game) {
    auto& balls = game.GetBalls();
    for (auto& ball : balls) {
        ball.speed.x *= 0.85f; // 减慢 15%
        ball.speed.y *= 0.85f;
    }
    game.SetSlowBallsActive(true);
    game.SetSlowBallsTimer(5.0f); // 5秒后恢复
}

void AddLife::ApplyEffect(Game& game) {
    game.GetLives()++;
}

void AddPoints::ApplyEffect(Game& game) {
    game.GetScore() += 50;
}

std::unordered_map<char, std::function<std::unique_ptr<PowerUp>()>> PowerUpFactory::creators;

std::unique_ptr<PowerUp> PowerUpFactory::Create(char type) {
    auto it = creators.find(type);
    if (it != creators.end()) {
        return it->second();
    }
    return nullptr;
}

void PowerUpFactory::Register(char type, std::function<std::unique_ptr<PowerUp>()> creator) {
    creators[type] = creator;
}

// --- end of 新增 ---

// ================= 游戏类实现 =================

Game::Game() :
    screenWidth(g_windowWidth),
    screenHeight(g_windowHeight),
    currentState(GameState::MENU), // ✅ 默认为菜单状态
    score(0),
    lives(3),  // ✅ 初始生命值设为 3
    ball({ screenWidth / 2.0f, screenHeight / 2.0f }, { 150.0f, -220.0f }, g_ballRadius), // ✅ 略微增快球速
    paddle(screenWidth / 2.0f - 50, screenHeight - 30, 100, 20, 400.0f),
    paddleOriginalWidth(100.0f)
{
    balls.push_back(ball);
}

void Game::Init() {
    // 注册道具工厂
    PowerUpFactory::Register('e', []() { return std::make_unique<ExpandPaddle>(); });
    PowerUpFactory::Register('b', []() { return std::make_unique<ExtraBall>(); });
    PowerUpFactory::Register('s', []() { return std::make_unique<SlowBalls>(); });
    PowerUpFactory::Register('l', []() { return std::make_unique<AddPoints>(); });
    PowerUpFactory::Register('n', []() { return std::make_unique<AddLife>(); });

    // ✅ 移除 Reset()！让游戏从 MENU 开始
    // Reset();  // ← 已删除！
}

void Game::Reset() {
    currentState = GameState::PLAYING;
    score = 0; // 分数重置为0
    lives = 3;  // ✅ 确保重置时生命值为 3

    // 重置球 - 带随机角度偏移，略快的速度
    float angle = -PI / 2 + (rand() % 30 - 15) * PI / 180.0f; // -90° ±15°
    float speed = 240.0f; // ✅ 略快的速度
    Vector2 initSpeed = { cosf(angle) * speed, sinf(angle) * speed };
    ball = Ball({ screenWidth / 2.0f, screenHeight / 2.0f }, initSpeed, g_ballRadius);
    balls.clear();
    balls.push_back(ball);

    // 重置挡板
    paddle = Paddle(screenWidth / 2.0f - 50, screenHeight - 30, 100, 20, 400.0f);
    paddleOriginalWidth = 100.0f;
    isPaddleModified = false;
    paddleModifyTimer = 0.0f;
    slowBallsActive = false;
    slowBallsTimer = 0.0f;

    // 重置砖块
    bricks.clear();
    int rows = 5;
    int cols = 10;
    float brickWidth = (screenWidth - (cols + 1) * 5) / cols; // 修正砖块宽度计算
    float brickHeight = 30;
    Color colors[] = { RED, ORANGE, YELLOW, GREEN, BLUE };

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            float x = 5 + c * (brickWidth + 5);
            float y = 50 + r * (brickHeight + 5);
            bricks.emplace_back(x, y, brickWidth, brickHeight, colors[r % 5]);
        }
    }

    // 清空道具
    powerUps.clear();

    // ✅ 清空粒子和拖尾
    particles.clear();
    ballTrails.clear();
    ballTrails.resize(balls.size()); // 为每个球分配一个拖尾
}

void Game::Update() {
    switch (currentState) {
    case GameState::MENU: UpdateMenu(); break;
    case GameState::PLAYING: UpdatePlaying(); break;
    case GameState::PAUSED: UpdatePaused(); break;
    case GameState::GAMEOVER: UpdateGameover(); break;
    case GameState::VICTORY: UpdateVictory(); break;
    case GameState::LEADERBOARD: UpdateLeaderboard(); break;
    }
}

void Game::UpdateMenu() {
    if (IsKeyPressed(KEY_ENTER)) {
        Reset(); // 重置游戏状态
        currentState = GameState::PLAYING;
    }
    if (IsKeyPressed(KEY_L)) {
        currentState = GameState::LEADERBOARD;
    }
    // 按O键直接进入游戏结束界面
    if (IsKeyPressed(KEY_O)) {
        currentState = GameState::GAMEOVER;
    }
}

void Game::UpdatePlaying() {
    // 更新挡板
    paddle.Move(screenWidth);

    // 更新球
    for (auto& ball : balls) {
        if (ball.active) {
            ball.Move();

            // ✅ 修正：只有当球真正掉到底部才扣命
            if (ball.position.y > screenHeight + g_ballRadius) { // 严格判断球心位置
                ball.active = false;
            }
        }
    }

    // 删除不活跃的球 —— ✅ 修复：只删除完全无效的球
    balls.erase(std::remove_if(balls.begin(), balls.end(), [](const Ball& b) { return !b.active; }), balls.end());

    // 如果没有活跃的球，扣除生命值
    if (balls.empty()) {
        lives--;
        if (lives <= 0) {
            currentState = GameState::GAMEOVER;
            return;
        }
        else {
            // 重生一个球 - 带随机角度偏移，略快的速度
            float angle = -PI / 2 + (rand() % 30 - 15) * PI / 180.0f;
            float speed = 240.0f; // ✅ 略快的速度
            Vector2 newBallVel = { cosf(angle) * speed, sinf(angle) * speed };
            Vector2 newBallPos = { paddle.rect.x + paddle.rect.width / 2.0f, paddle.rect.y - g_ballRadius - 5 };
            balls.emplace_back(newBallPos, newBallVel, g_ballRadius);
        }
    }

    // 更新道具
    for (auto& powerUp : powerUps) {
        powerUp.Move();
    }
    // 删除越界道具 —— ✅ 修复：捕获 [this]，允许访问成员变量 screenHeight
    powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(), [this](const PowerUpItem& p) {
        return !p.active || p.position.y > this->screenHeight;
        }), powerUps.end());

    // 检测碰撞
    CheckCollision();
    CheckPowerUpCollision();

    // 检查游戏结束条件
    if (bricks.empty()) {
        currentState = GameState::VICTORY;
    }

    // 检查暂停
    if (IsKeyPressed(KEY_P)) {
        currentState = GameState::PAUSED;
    }

    // 检查直接结束游戏
    if (IsKeyPressed(KEY_O)) {
        currentState = GameState::GAMEOVER;
    }

    // 更新道具持续时间
    if (isPaddleModified) {
        paddleModifyTimer -= GetFrameTime();
        if (paddleModifyTimer <= 0.0f) {
            paddle.rect.width = paddleOriginalWidth;
            isPaddleModified = false;
        }
    }
    if (slowBallsActive) {
        slowBallsTimer -= GetFrameTime();
        if (slowBallsTimer <= 0.0f) {
            for (auto& ball : balls) {
                ball.speed.x /= 0.85f;
                ball.speed.y /= 0.85f;
            }
            slowBallsActive = false;
        }
    }

    // ✅ 更新粒子系统
    UpdateParticles(GetFrameTime());

    // ✅ 更新拖尾系统
    UpdateBallTrails();
}

void Game::UpdatePaused() {
    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ENTER)) {
        currentState = GameState::PLAYING;
    }
    // 按O键结束游戏
    if (IsKeyPressed(KEY_O)) {
        currentState = GameState::GAMEOVER;
    }
}

void Game::UpdateGameover() {
    if (IsKeyPressed(KEY_ENTER)) {
        Reset(); // 重新开始
        currentState = GameState::PLAYING;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        currentState = GameState::MENU; // 返回菜单
    }
    if (IsKeyPressed(KEY_L)) {
        AddScoreToLeaderboard(); // 将当前分数加入排行榜
        currentState = GameState::LEADERBOARD;
    }
}

void Game::UpdateVictory() {
    if (IsKeyPressed(KEY_ENTER)) {
        AddScoreToLeaderboard();
        currentState = GameState::LEADERBOARD;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        currentState = GameState::MENU;
    }
}

void Game::UpdateLeaderboard() {
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) {
        currentState = GameState::MENU;
    }
    // 按O键也可以退出排行榜
    if (IsKeyPressed(KEY_O)) {
        currentState = GameState::MENU;
    }
}

void Game::CheckCollision() {
    for (auto& ball : balls) {
        if (!ball.active) continue;

        // 球与挡板碰撞
        if (CheckCollisionCircleRec(ball.position, ball.radius, paddle.rect)) {
            // 计算碰撞点相对于挡板中心的位置
            float hitPos = (ball.position.x - (paddle.rect.x + paddle.rect.width / 2.0f)) / (paddle.rect.width / 2.0f);
            // 限制偏转角度（最大 ±60°）
            float maxAngle = PI / 3.0f; // 60度
            float angle = hitPos * maxAngle;
            float speed = sqrtf(ball.speed.x * ball.speed.x + ball.speed.y * ball.speed.y);
            ball.speed.x = cosf(angle) * speed;
            ball.speed.y = -fabsf(sinf(angle) * speed); // 向上反弹
            // 防止卡入挡板
            ball.position.y = paddle.rect.y - ball.radius - 1;
        }

        // 球与砖块碰撞
        for (auto& brick : bricks) {
            if (!brick.active) continue;

            Rectangle brickRect = brick.rect;
            Vector2 ballCenter = ball.position;
            Vector2 brickCenter = { brickRect.x + brickRect.width / 2.0f, brickRect.y + brickRect.height / 2.0f };

            // 计算球心到砖块中心的向量
            Vector2 toBrick = { brickCenter.x - ballCenter.x, brickCenter.y - ballCenter.y };
            float dist = sqrtf(toBrick.x * toBrick.x + toBrick.y * toBrick.y);

            // 如果距离小于半径+半宽/高，则发生碰撞
            if (dist < ball.radius + fmaxf(brickRect.width / 2.0f, brickRect.height / 2.0f)) {
                // 判断碰撞边（简化版：根据相对位置）
                bool hitTop = ballCenter.y < brickCenter.y && fabsf(ballCenter.x - brickCenter.x) < brickRect.width / 2.0f;
                bool hitBottom = ballCenter.y > brickCenter.y && fabsf(ballCenter.x - brickCenter.x) < brickRect.width / 2.0f;
                bool hitLeft = ballCenter.x < brickCenter.x && fabsf(ballCenter.y - brickCenter.y) < brickRect.height / 2.0f;
                bool hitRight = ballCenter.x > brickCenter.x && fabsf(ballCenter.y - brickCenter.y) < brickRect.height / 2.0f;

                // 优先处理垂直碰撞（上下），再处理水平（左右）
                if (hitTop || hitBottom) {
                    // 垂直碰撞：法向量为 (0, ±1)
                    ball.speed.y *= -1;
                    // 位置修正：确保球在砖块外
                    if (hitTop) {
                        ball.position.y = brickRect.y - ball.radius - 1;
                    }
                    else {
                        ball.position.y = brickRect.y + brickRect.height + ball.radius + 1;
                    }
                }
                else if (hitLeft || hitRight) {
                    // 水平碰撞：法向量为 (±1, 0)
                    ball.speed.x *= -1;
                    if (hitLeft) {
                        ball.position.x = brickRect.x - ball.radius - 1;
                    }
                    else {
                        ball.position.x = brickRect.x + brickRect.width + ball.radius + 1;
                    }
                }
                else {
                    // 斜角碰撞：使用反射公式
                    // 法向量指向砖块中心
                    Vector2 normal = { toBrick.x / dist, toBrick.y / dist };
                    // 反射公式：v' = v - 2*(v·n)*n
                    float dot = ball.speed.x * normal.x + ball.speed.y * normal.y;
                    ball.speed.x -= 2 * dot * normal.x;
                    ball.speed.y -= 2 * dot * normal.y;
                    // 位置修正：沿法向量推出
                    ball.position.x += normal.x * (ball.radius + 1);
                    ball.position.y += normal.y * (ball.radius + 1);
                }

                // ✅ 确保速度不过大（防止超速穿透）
                float maxSpeed = 280.0f; // ✅ 略快的最大速度
                float currentSpeed = sqrtf(ball.speed.x * ball.speed.x + ball.speed.y * ball.speed.y);
                if (currentSpeed > maxSpeed) {
                    ball.speed.x *= maxSpeed / currentSpeed;
                    ball.speed.y *= maxSpeed / currentSpeed;
                }

                // 标记砖块为销毁
                brick.active = false;
                SpawnBrickShatterParticles(brick.rect, brick.color);
                score += 5; // 每砖5分

                // 道具生成（保持原概率分布）
                int randomNum = rand() % 100;
                if (randomNum < 15) { // 15% 概率蓝色块
                    powerUps.emplace_back(Vector2{ brick.rect.x + brick.rect.width / 2, brick.rect.y + brick.rect.height / 2 }, 'e');
                }
                else if (randomNum < 50) { // 35% 概率红色块
                    powerUps.emplace_back(Vector2{ brick.rect.x + brick.rect.width / 2, brick.rect.y + brick.rect.height / 2 }, 'b');
                }
                else if (randomNum < 65) { // 15% 概率紫色块
                    powerUps.emplace_back(Vector2{ brick.rect.x + brick.rect.width / 2, brick.rect.y + brick.rect.height / 2 }, 's');
                }
                else if (randomNum < 70) { // 5% 概率金色块
                    powerUps.emplace_back(Vector2{ brick.rect.x + brick.rect.width / 2, brick.rect.y + brick.rect.height / 2 }, 'l');
                }
                else { // 30% 概率绿色块
                    powerUps.emplace_back(Vector2{ brick.rect.x + brick.rect.width / 2, brick.rect.y + brick.rect.height / 2 }, 'n');
                }

                break; // 一次只撞一个砖块
            }
        }

        // 边界反弹（已在 Ball::Move 中处理）
    }
}

void Game::CheckPowerUpCollision() {
    for (auto& powerUp : powerUps) {
        if (!powerUp.active) continue;

        Rectangle powerUpRect = { powerUp.position.x - 10, powerUp.position.y - 10, 20, 20 };
        if (CheckCollisionRecs(paddle.rect, powerUpRect)) {
            powerUp.active = false;
            auto effect = PowerUpFactory::Create(powerUp.type);
            if (effect) {
                effect->ApplyEffect(*this);
            }
        }
    }
}

void Game::AddScoreToLeaderboard() {
    LeaderboardEntry entry;
    entry.score = score;
    entry.timestamp = time(nullptr);
    leaderboard.push_back(entry);

    // 排序并限制数量
    std::sort(leaderboard.begin(), leaderboard.end());
    if (leaderboard.size() > 10) {
        leaderboard.resize(10);
    }

    // 保存到文件
    std::ofstream file("leaderboard.txt");
    if (file.is_open()) {
        for (const auto& entry : leaderboard) {
            file << entry.score << "," << entry.timestamp << "\n";
        }
        file.close();
    }
}

void Game::Draw() {
    switch (currentState) {
    case GameState::MENU:
        DrawText("BREAKOUT", 280, 200, 40, DARKBLUE);
        DrawText("Press ENTER to Start", 260, 300, 20, DARKGRAY);
        DrawText("Press L for Leaderboard", 240, 330, 20, DARKGRAY);
        DrawText("Press O to End Game", 240, 360, 20, DARKGRAY);
        break;
    case GameState::PLAYING:
        // 绘制球
        for (const auto& ball : balls) {
            ball.Draw();
        }

        // ✅ 绘制小球拖尾
        DrawBallTrails();

        // ✅ 绘制粒子特效
        DrawParticles();

        // 绘制挡板
        paddle.Draw();

        // 绘制砖块
        for (const auto& brick : bricks) {
            brick.Draw();
        }

        // 绘制道具
        for (const auto& powerUp : powerUps) {
            powerUp.Draw();
        }

        // 绘制UI
        DrawText(("Score: " + std::to_string(score)).c_str(), 10, 10, 20, BLACK);
        DrawText(("Lives: " + std::to_string(lives)).c_str(), screenWidth - 100, 10, 20, BLACK);
        break;
    case GameState::PAUSED:
        DrawText("PAUSED", screenWidth / 2 - 50, screenHeight / 2 - 20, 40, DARKBLUE);
        DrawText("Press P or ENTER to Resume", screenWidth / 2 - 150, screenHeight / 2 + 20, 20, DARKGRAY);
        DrawText("Press O to End Game", screenWidth / 2 - 100, screenHeight / 2 + 50, 20, DARKGRAY);
        break;
    case GameState::GAMEOVER:
        DrawText("GAME OVER", screenWidth / 2 - 100, screenHeight / 2 - 60, 40, RED);
        DrawText(("Score: " + std::to_string(score)).c_str(), screenWidth / 2 - 50, screenHeight / 2 - 10, 30, BLACK);
        DrawText("Press ENTER to Restart", screenWidth / 2 - 100, screenHeight / 2 + 40, 20, DARKGRAY);
        DrawText("Press ESC for Menu", screenWidth / 2 - 80, screenHeight / 2 + 70, 20, DARKGRAY);
        DrawText("Press L for Leaderboard", screenWidth / 2 - 100, screenHeight / 2 + 100, 20, DARKGRAY);
        break;
    case GameState::VICTORY:
        DrawText("VICTORY!", screenWidth / 2 - 80, screenHeight / 2 - 40, 40, GREEN);
        DrawText(("Score: " + std::to_string(score)).c_str(), screenWidth / 2 - 50, screenHeight / 2, 20, BLACK);
        DrawText("Press ENTER for Leaderboard", screenWidth / 2 - 120, screenHeight / 2 + 40, 20, DARKGRAY);
        DrawText("Press ESC for Menu", screenWidth / 2 - 80, screenHeight / 2 + 70, 20, DARKGRAY);
        break;
    case GameState::LEADERBOARD:
        DrawText("LEADERBOARD", screenWidth / 2 - 100, 50, 30, DARKBLUE);
        int y = 100;
        for (size_t i = 0; i < leaderboard.size(); i++) {
            std::string text = std::to_string(i + 1) + ". " + std::to_string(leaderboard[i].score);
            DrawText(text.c_str(), screenWidth / 2 - 100, y, 20, BLACK);
            y += 30;
        }
        DrawText("Press ENTER or ESC to Return", screenWidth / 2 - 120, screenHeight - 50, 20, DARKGRAY);
        break;
    }
}

// ✅ 粒子与拖尾辅助函数实现

void Game::SpawnParticle(Vector2 pos, Vector2 vel, Color color, float maxLife) {
    particles.emplace_back(pos, vel, color, maxLife);
}

void Game::SpawnBrickShatterParticles(const Rectangle& brickRect, Color brickColor) {
    // 生成 10-20 个粒子
    int particleCount = 10 + rand() % 11;
    for (int i = 0; i < particleCount; i++) {
        Vector2 pPos = {
            brickRect.x + static_cast<float>(rand() % static_cast<int>(brickRect.width)),
            brickRect.y + static_cast<float>(rand() % static_cast<int>(brickRect.height))
        };
        Vector2 pVel = {
            (static_cast<float>(rand() % 200) - 100.0f) / 10.0f,  // -10 到 10
            (static_cast<float>(rand() % 200) - 100.0f) / 10.0f   // -10 到 10
        };
        SpawnParticle(pPos, pVel, brickColor, 0.5f);
    }
}

void Game::UpdateParticles(float dt) {
    for (auto& particle : particles) {
        particle.Update(dt);
    }
    // 删除不活跃的粒子
    particles.erase(std::remove_if(particles.begin(), particles.end(),
        [](const Particle& p) { return !p.active; }), particles.end());
}

void Game::DrawParticles() const {
    for (const auto& particle : particles) {
        particle.Draw();
    }
}

void Game::UpdateBallTrails() {
    // 确保拖尾数量与球数量匹配
    if (ballTrails.size() != balls.size()) {
        ballTrails.resize(balls.size());
    }

    // 为每个活跃的球添加当前位置到其拖尾
    for (size_t i = 0; i < balls.size() && i < ballTrails.size(); i++) {
        if (balls[i].active) {
            ballTrails[i].AddPoint(balls[i].position);
        }
    }
}

void Game::DrawBallTrails() const {
    for (const auto& trail : ballTrails) {
        trail.Draw();
    }
}