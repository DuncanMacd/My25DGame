#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct Obstacle {
    Vector3 pos;
    float height;
    Color color;
};

// Rear-above view placeholder ship sprite (flatter profile so it looks level with the ground)
// Later, replace this call with: Texture2D shipTex = LoadTexture("assets/player.png");
Texture2D CreatePlaceholderShipSprite() {
    Image img = GenImageColor(64, 64, BLANK);

    // Wide, flatter swept wings (seen from slightly behind & above)
    ImageDrawTriangle(&img, { 32.0f, 24.0f }, { 2.0f, 40.0f }, { 62.0f, 40.0f }, SKYBLUE);
    // Subtle dark underside edge for depth
    ImageDrawRectangle(&img, 6, 40, 52, 3, Color{ 45, 95, 130, 255 });
    // Compact central fuselage
    ImageDrawTriangle(&img, { 32.0f, 19.0f }, { 19.0f, 42.0f }, { 45.0f, 42.0f }, RAYWHITE);
    // Cockpit canopy viewed from behind/above
    ImageDrawCircle(&img, 32, 30, 5, DARKBLUE);
    // Twin rear engine thrusters
    ImageDrawCircle(&img, 24, 41, 4, ORANGE);
    ImageDrawCircle(&img, 40, 41, 4, ORANGE);
    ImageDrawCircle(&img, 24, 41, 2, YELLOW);
    ImageDrawCircle(&img, 40, 41, 2, YELLOW);

    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}

int main() {
    const int screenWidth = 1280;
    const int screenHeight = 720;
    InitWindow(screenWidth, screenHeight, "2.5D Planetary Flight Prototype");
    SetTargetFPS(60);

    Texture2D shipTex = CreatePlaceholderShipSprite();

    // Higher camera looking down onto the player and planet surface
    Camera3D camera{};
    camera.position   = { 0.0f, 6.0f, 7.5f };
    camera.target     = { 0.0f, 1.4f, -10.0f };
    camera.up         = { 0.0f, 1.0f, 0.0f };
    camera.fovy       = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    // Player flight state
    float playerX = 0.0f;
    float playerY = 2.6f;
    const float moveSpeedX = 14.0f;
    const float moveSpeedY = 8.0f;
    const float flightHalfWidth = 11.0f;

    // Horizon tilt (camera roll) & ship banking angles (in radians)
    float cameraRoll = 0.0f;
    float shipBank = 0.0f;

    // World scrolling state
    float worldSpeed = 32.0f;
    float groundScroll = 0.0f;
    float spawnTimer = 0.0f;
    int hits = 0;

    std::vector<Obstacle> obstacles;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        // --- 1. INPUT ---
        float inputX = 0.0f;
        float inputY = 0.0f;

        if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) inputX -= 1.0f;
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) inputX += 1.0f;
        if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) inputY += 1.0f;
        if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) inputY -= 1.0f;

        // --- 2. UPDATE PLAYER & CAMERA ---
        playerX = std::clamp(playerX + inputX * moveSpeedX * dt, -flightHalfWidth, flightHalfWidth);
        playerY = std::clamp(playerY + inputY * moveSpeedY * dt, 1.2f, 6.0f);

        float hoverY = playerY + static_cast<float>(std::sin(GetTime() * 4.5)) * 0.10f;

        // Smooth horizon tilt and ship bank
        float targetCameraRoll = inputX * 0.22f;
        float targetShipBank   = inputX * 0.52f;

        float smooth = std::min(1.0f, 6.5f * dt);
        cameraRoll += (targetCameraRoll - cameraRoll) * smooth;
        shipBank   += (targetShipBank   - shipBank)   * smooth;

        // Higher camera looking down at the player & planet surface
        camera.position.x = playerX * 0.55f;
        camera.position.y = hoverY + 3.4f;  // Camera sits well above the ship
        camera.position.z = 7.5f;

        camera.target.x   = playerX * 0.35f;
        camera.target.y   = hoverY - 1.2f;  // Aimed downward past the ship
        camera.target.z   = -10.0f;

        camera.up         = { std::sin(cameraRoll), std::cos(cameraRoll), 0.0f };

        // --- 3. UPDATE WORLD & OBSTACLES ---
        groundScroll = std::fmod(groundScroll + worldSpeed * dt, 5.0f);

        spawnTimer += dt;
        if (spawnTimer >= 0.35f) {
            spawnTimer = 0.0f;
            float randX = static_cast<float>(GetRandomValue(-110, 110)) / 10.0f;
            float randHeight = static_cast<float>(GetRandomValue(18, 55)) / 10.0f;
            Color randCol = (randHeight > 3.8f) ? RED : ORANGE;
            obstacles.push_back({ { randX, randHeight * 0.5f, -110.0f }, randHeight, randCol });
        }

        for (auto it = obstacles.begin(); it != obstacles.end(); ) {
            it->pos.z += worldSpeed * dt;

            bool hitX = std::abs(it->pos.x - playerX) < 1.35f;
            bool hitZ = std::abs(it->pos.z - 0.0f) < 1.0f;
            bool hitY = (hoverY - 0.45f) < it->height;

            if (hitX && hitZ && hitY) {
                hits++;
                it = obstacles.erase(it);
                continue;
            }

            if (it->pos.z > 9.0f) {
                it = obstacles.erase(it);
            } else {
                ++it;
            }
        }

        // --- 4. RENDER ---
        BeginDrawing();
        ClearBackground(Color{ 14, 16, 34, 255 });

        BeginMode3D(camera);
            // Extended planet surface so the horizon stays crisp from the higher camera
            DrawPlane({ 0.0f, 0.0f, -60.0f }, { 320.0f, 180.0f }, Color{ 38, 32, 54, 255 });

            // Scrolling horizontal horizon lines
            for (float z = 10.0f; z > -130.0f; z -= 5.0f) {
                float lineZ = z + groundScroll;
                DrawLine3D({ -140.0f, 0.02f, lineZ }, { 140.0f, 0.02f, lineZ }, Color{ 95, 70, 130, 255 });
            }

            // Longitudinal ground lines
            for (float x = -120.0f; x <= 120.0f; x += 8.0f) {
                DrawLine3D({ x, 0.02f, 10.0f }, { x, 0.02f, -130.0f }, Color{ 65, 50, 95, 255 });
            }

            // Draw surface obstacles
            for (const auto& obj : obstacles) {
                DrawCube(obj.pos, 1.6f, obj.height, 1.6f, obj.color);
                DrawCubeWires(obj.pos, 1.6f, obj.height, 1.6f, BLACK);
            }

            // Player ground shadow
            float shadowRadius = std::clamp(1.25f - (hoverY * 0.11f), 0.45f, 1.15f);
            DrawCylinder({ playerX, 0.03f, 0.0f }, shadowRadius, shadowRadius, 0.01f, 16, Fade(BLACK, 0.45f));

            // Draw player sprite tilted slightly forward (-0.45f on Z) so it lies flatter along the flight path
            Vector3 playerPos  = { playerX, hoverY, 0.0f };
            Vector3 shipUp     = { std::sin(shipBank), std::cos(shipBank), -0.45f };
            Rectangle source   = { 0.0f, 0.0f, static_cast<float>(shipTex.width), static_cast<float>(shipTex.height) };
            Vector2 spriteSize = { 2.4f, 2.4f };
            Vector2 origin     = { spriteSize.x * 0.5f, spriteSize.y * 0.5f };

            DrawBillboardPro(camera, shipTex, source, playerPos, shipUp, spriteSize, origin, 0.0f, WHITE);
        EndMode3D();

        // 2D HUD
        DrawText("A/D or Left/Right: Bank & Steer  |  W/S or Up/Down: Altitude", 20, 20, 20, RAYWHITE);
        DrawText(TextFormat("Altitude: %.1fm   Hits: %d", playerY, hits), 20, 50, 22, YELLOW);
        DrawFPS(screenWidth - 100, 20);

        EndDrawing();
    }

    UnloadTexture(shipTex);
    CloseWindow();
    return 0;
}