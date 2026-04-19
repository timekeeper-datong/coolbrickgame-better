#define CATCH_CONFIG_MAIN
#include "catch_amalgamated.cpp"

#include "raylib.h"
#include "Game.h"

// 声明待测试的函数
bool isColliding(const Ball& b, const Paddle& p);

TEST_CASE("Ball collision with Paddle", "[collision]") {
    // 1. 设置 Ball
    // 修复 C2512 for Ball: 使用构造函数
    Ball ball = Ball({ 400.0f, 500.0f }, { 0.0f, 0.0f }, 10.0f);

    // 2. 设置 Paddle
    // 修复 C2512 for Paddle: 直接调用 Paddle 的构造函数
    // Paddle(float x, float y, float w, float h, float spd)
    Paddle paddle = Paddle(350.0f, 550.0f, 100.0f, 20.0f, 5.0f); // x, y, w, h, speed

    // 3. 执行断言
    CHECK(isColliding(ball, paddle) == false);

    // 4. 移动球使其碰撞
    ball.position.y = 540.0f; // 球底部 550，刚好接触板顶部
    CHECK(isColliding(ball, paddle) == true);
}