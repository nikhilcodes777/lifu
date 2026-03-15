#pragma once

#include <vector>
#include "entities.hpp"
#include "theme.hpp"

class World {
public:
    static constexpr usize HIST_LEN = 300;

    Rng rng;
    f32 width, height;

    std::vector<Fauna> fauna;
    std::vector<Flora> flora;
    std::vector<WaterPool> water_pools;

    f32 cell_size = 50.f;
    usize cols = 0, rows = 0;
    std::vector<std::vector<usize>> fauna_grid;
    std::vector<std::vector<usize>> flora_grid;

    f32 time_passed = 0.f;
    Season season = Season::Spring;
    f32 season_timer = 0.f;
    f32 season_duration = 70.f;

    f32 flora_spawn_timer = 0.f;
    f32 flora_spawn_rate = 0.07f;
    usize max_flora = 550;

    u16 pop_hist_herb[HIST_LEN] = {0};
    u16 pop_hist_carn[HIST_LEN] = {0};
    u16 pop_hist_omni[HIST_LEN] = {0};
    usize pop_hist_idx = 0;
    f32 pop_hist_timer = 0.f;

    usize stats_starved=0, stats_eaten=0, stats_old_age=0, stats_disease=0, stats_infections_total=0, stats_births=0;

    World(u64 seed, f32 w, f32 h);

    void spawnWaterPool();
    void spawnFlora();
    void spawnFauna(bool carn);

    void update(f32 dt);
    void draw() const;
    void drawUI(i32 screen_width, f32 time_scale,const Font& font) const;

private:
    usize getGridIndex(Vec2 pos) const;
};
