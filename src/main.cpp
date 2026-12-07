#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Obstacle {
    Vector3 pos;
    Color color;
};

int main() {
    const int screenWidth = 1280;
    const int screenHeight = 720;
    InitWindow(screenWidth, screenHeight, "2.5D Behind-View Prototype");
    SetTargetFPS(60);

    // Camera positioned behind and slightly above the player, looking into -Z
    Camera3D camera{};
    camera.position = { 0.0f, 3.2f, 6.5f };
    camera.target   = { 0.0f, 1.0f, -15.0f };
    camera.up       = { 0.0f, 1.0f, 0.0f };
    camera.fovy     = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    // Player state
    float playerX = 0.0f;
    const float playerSpeed = 12.0f;
    const float trackHalfWidth = 6.5f;

    // World scrolling state
    float worldSpeed = 28.0f;
    float groundScroll = 0.0f;
    float spawnTimer = 0.0f;
    int hits = 0;

    std::vector<Obstacle> obstacles;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // --- 1. INPUT & UPDATE ---
        if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  playerX -= playerSpeed * dt;
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) playerX += playerSpeed * dt;
        playerX = std::clamp(playerX, -trackHalfWidth, trackHalfWidth);

        // Subtle camera follow makes behind-view movement feel much better
        camera.position.x = playerX * 0.45f;
        camera.target.x   = playerX * 0.25f;

        // Scroll ground lines toward the camera (+Z)
        groundScroll = std::fmod(groundScroll + worldSpeed * dt, 4.0f);

        // Spawn obstacles in the distance (-Z)
        spawnTimer += dt;
        if (spawnTimer >= 0.45f) {
            spawnTimer = 0.0f;
            float randX = static_cast<float>(GetRandomValue(-60, 60)) / 10.0f;
            Color randCol = (GetRandomValue(0, 1) == 0) ? RED : ORANGE;
            obstacles.push_back({ { randX, 1.0f, -75.0f }, randCol });
        }

        // Move obstacles toward the player (+Z) and check collisions
        for (auto it = obstacles.begin(); it != obstacles.end(); ) {
            it->pos.z += worldSpeed * dt;

            // Simple 2.5D collision check near player (z = 0)
            bool hitX = std::abs(it->pos.x - playerX) < 1.1f;
            bool hitZ = std::abs(it->pos.z - 0.0f) < 1.0f;
            if (hitX && hitZ) {
                hits++;
                it = obstacles.erase(it);
                continue;
            }

            // Remove once it scrolls past the camera
            if (it->pos.z > 8.0f) {
                it = obstacles.erase(it);
            } else {
                ++it;
            }
        }

        // --- 2. RENDER ---
        BeginDrawing();
        ClearBackground(Color{ 18, 18, 32, 255 }); // Dark sky

        BeginMode3D(camera);
            // Ground plane
            DrawPlane({ 0.0f, 0.0f, -35.0f }, { 20.0f, 90.0f }, Color{ 35, 35, 55, 255 });

            // Scrolling horizontal speed lines
            for (float z = 8.0f; z > -80.0f; z -= 4.0f) {
                float lineZ = z + groundScroll;
                DrawLine3D({ -trackHalfWidth - 1.0f, 0.02f, lineZ },
                           {  trackHalfWidth + 1.0f, 0.02f, lineZ }, SKYBLUE);
            }

            // Side lane borders
            DrawLine3D({ -trackHalfWidth - 1.0f, 0.02f, 8.0f }, { -trackHalfWidth - 1.0f, 0.02f, -80.0f }, MAGENTA);
            DrawLine3D({  trackHalfWidth + 1.0f, 0.02f, 8.0f }, {  trackHalfWidth + 1.0f, 0.02f, -80.0f }, MAGENTA);

            // Draw scrolling objects
            // TIP: Swap DrawCube() for DrawBillboard(camera, myTexture, obj.pos, 2.0f, WHITE) for 2D sprites!
            for (const auto& obj : obstacles) {
                DrawCube(obj.pos, 1.2f, 2.0f, 1.2f, obj.color);
                DrawCubeWires(obj.pos, 1.2f, 2.0f, 1.2f, BLACK);
            }

            // Draw player
            Vector3 playerPos = { playerX, 0.75f, 0.0f };
            DrawCube(playerPos, 1.2f, 1.5f, 1.0f, LIME);
            DrawCubeWires(playerPos, 1.2f, 1.5f, 1.0f, DARKGREEN);
        EndMode3D();

        // 2D HUD overlay
        DrawText("A / D or Left / Right to steer", 20, 20, 20, RAYWHITE);
        DrawText(TextFormat("Hits: %d", hits), 20, 50, 24, YELLOW);
        DrawFPS(screenWidth - 100, 20);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
