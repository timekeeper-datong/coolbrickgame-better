#include "Game.h"
#include "raylib.h"

int main() {
    // 1. 初始化窗口 (使用全局变量配置)
    InitWindow(g_windowWidth, g_windowHeight, g_windowTitle.c_str());
    SetTargetFPS(60);

    // 2. 创建游戏实例并初始化
    Game game;
    game.Init();

    // 3. 游戏主循环
    while (!WindowShouldClose()) {
        game.Update();

        BeginDrawing(); // ✅ 开始绘图
        ClearBackground(RAYWHITE); // ✅ 清屏（可选，但推荐）
        game.Draw();              // ✅ 在这里调用游戏绘制
        EndDrawing();   // ✅ 结束绘图（将缓冲区内容显示到屏幕）
    }

    // 4. 清理资源
    CloseWindow();
    return 0;
}