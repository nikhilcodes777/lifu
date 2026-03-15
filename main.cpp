#include <raylib.h>
#include "world.hpp"
#include "recorder.hpp"
#include <cstring>
#include <algorithm>

int main(int argc, char** argv) {
    constexpr u8  FPS = 60;
    const char* record_path = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--record") == 0 && i + 1 < argc)
            record_path = argv[++i];
    }
    constexpr i32 SCREEN_W = 1120;
    constexpr i32 SCREEN_H = 720;
    constexpr f32 WORLD_W  = 820.f;
    InitWindow(SCREEN_W, SCREEN_H, "Neural Ecosystem");
    Font ui_font = LoadFontEx("fonts/Poppins-Medium.ttf", 24, nullptr, 0);
    if (ui_font.texture.id != 0) {
        SetTextureFilter(ui_font.texture, TEXTURE_FILTER_BILINEAR);
    } else {
        ui_font = GetFontDefault();
    }
    SetTargetFPS(FPS);

    World world(Rng::timeSeed(), WORLD_W, static_cast<f32>(SCREEN_H));

    for (i32 i=0; i< 7;  ++i) world.spawnWaterPool();
    for (i32 i=0; i<300; ++i) world.spawnFlora();
    for (i32 i=0; i< 90; ++i) world.spawnFauna(false);
    for (i32 i=0; i<  5; ++i) world.spawnFauna(true);

    if (!world.fauna.empty()) {
        world.fauna[0].is_infected = true;
        world.fauna[0].infection_timer = 0.f;
        world.stats_infections_total++;
    }

    f32 time_scale = 1.5f;
    SetExitKey(KEY_Q);
    FfmpegRecorder recorder;

    if (record_path) {
        const f32 cycle_real = 4.f * world.season_duration / time_scale;
        recorder.start(SCREEN_W, SCREEN_H, FPS, record_path, cycle_real);
    }
    RenderTexture2D target = LoadRenderTexture(SCREEN_W, SCREEN_H);
    while (!WindowShouldClose()) {
        const f32 dt = GetFrameTime();
        
        if (IsKeyPressed(KEY_ONE))   time_scale =  1.f;
        if (IsKeyPressed(KEY_TWO))   time_scale =  2.f;
        if (IsKeyPressed(KEY_THREE)) time_scale =  5.f;
        if (IsKeyPressed(KEY_FOUR))  time_scale = 10.f;
        if (IsKeyPressed(KEY_FIVE))  time_scale = 20.f;

        constexpr f32 STEP = 1.f / FPS;
        for (f32 rem = dt * time_scale; rem > 0.f; rem -= STEP) {
            world.update(std::min(rem, STEP));
        }


        BeginTextureMode(target);
            world.draw();
            world.drawUI(SCREEN_W, time_scale, ui_font);
        EndTextureMode();

        BeginDrawing();
            world.draw();
            world.drawUI(SCREEN_W, time_scale,ui_font);
        EndDrawing();
        if (recorder.recording){
        Image frame = LoadImageFromTexture(target.texture);
            if(!recorder.captureFrame(frame,dt)) {
                break;
            }
        }
    }
    UnloadRenderTexture(target);
    CloseWindow();
    
    return 0;
}
