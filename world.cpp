#include "world.hpp"
#include <algorithm>
#include <cstdio>

inline Vector2 toRl(Vec2 v) { return {v.x, v.y}; }

Brain Brain::random(Rng& rng) {
    Brain b;
    for (i32 i = 0; i < IN;  ++i)
        for (i32 j = 0; j < HID; ++j)
            b.weights_ih[i][j] = rng.nextFloat() * 2.f - 1.f;
    for (i32 i = 0; i < HID; ++i) {
        b.bias_h[i] = rng.nextFloat() * 2.f - 1.f;
        for (i32 j = 0; j < OUT; ++j)
            b.weights_ho[i][j] = rng.nextFloat() * 2.f - 1.f;
    }
    for (i32 i = 0; i < OUT; ++i)
        b.bias_o[i] = rng.nextFloat() * 2.f - 1.f;
    return b;
}

Brain Brain::mutated(Rng& rng) const {
    Brain b = *this;
    constexpr f32 MC = 0.12f;
    for (i32 i = 0; i < IN;  ++i)
        for (i32 j = 0; j < HID; ++j)
            if (rng.chance(MC)) b.weights_ih[i][j] += rng.nextFloat() * 0.4f - 0.2f;
    for (i32 i = 0; i < HID; ++i) {
        if (rng.chance(MC)) b.bias_h[i] += rng.nextFloat() * 0.4f - 0.2f;
        for (i32 j = 0; j < OUT; ++j)
            if (rng.chance(MC)) b.weights_ho[i][j] += rng.nextFloat() * 0.4f - 0.2f;
    }
    for (i32 i = 0; i < OUT; ++i)
        if (rng.chance(MC)) b.bias_o[i] += rng.nextFloat() * 0.4f - 0.2f;
    return b;
}

void Brain::feedForward(const f32 inputs[IN], f32 outputs[OUT]) const {
    f32 hidden[HID] = {};
    for (i32 j = 0; j < HID; ++j) {
        f32 s = bias_h[j];
        for (i32 i = 0; i < IN; ++i) s += inputs[i] * weights_ih[i][j];
        hidden[j] = leakyreluF(s);
    }
    for (i32 j = 0; j < OUT; ++j) {
        f32 s = bias_o[j];
        for (i32 i = 0; i < HID; ++i) s += hidden[i] * weights_ho[i][j];
        outputs[j] = sigmoidF(s);
    }
}

World::World(u64 seed, f32 w, f32 h) : rng(seed), width(w), height(h) {
    cols = static_cast<usize>(w / cell_size) + 1;
    rows = static_cast<usize>(h / cell_size) + 1;
    fauna_grid.resize(cols * rows);
    flora_grid.resize(cols * rows);
    fauna.reserve(256);
    flora.reserve(600);
    water_pools.reserve(16);
}

usize World::getGridIndex(Vec2 pos) const {
    i32 c = clamp(static_cast<i32>(pos.x / cell_size), 0, static_cast<i32>(cols - 1));
    i32 r = clamp(static_cast<i32>(pos.y / cell_size), 0, static_cast<i32>(rows - 1));
    return static_cast<usize>(r) * cols + static_cast<usize>(c);
}

void World::spawnWaterPool() {
    water_pools.push_back({
        {40.f + rng.nextFloat()*(width-80.f), 40.f + rng.nextFloat()*(height-80.f)},
        22.f + rng.nextFloat()*28.f
    });
}

void World::spawnFlora() {
    if (flora.size() >= max_flora) return;
    Vec2 pos = {rng.nextFloat()*width, rng.nextFloat()*height};
    
    if (!water_pools.empty() && rng.chance(0.45f)) {
        const WaterPool& p = water_pools[rng.nextUInt(water_pools.size())];
        f32 a = rng.nextFloat()*constants::TWO_PI;
        f32 r = p.radius + 10.f + rng.nextFloat()*90.f;
        pos = {clamp(p.pos.x + std::cos(a)*r, 0.f, width), clamp(p.pos.y + std::sin(a)*r, 0.f, height)};
    }
    flora.push_back({pos, 55.f+rng.nextFloat()*25.f, 2.5f+rng.nextFloat()*3.5f, true, rng.nextFloat()*0.3f});
}

void World::spawnFauna(bool carn) {
    Fauna f;
    f.pos       = {rng.nextFloat()*width, rng.nextFloat()*height};
    f.velocity  = {(rng.nextFloat()-0.5f)*20.f, (rng.nextFloat()-0.5f)*20.f};
    f.speed      = carn ? 55.f : 50.f;  f.max_speed = carn ? 80.f : 75.f;
    f.size       = carn ? 10.f :  6.f;  
    f.fov_radius = carn ? 120.f: 140.f; 
    f.state     = FaunaState::Wandering; f.alive = true;
    f.max_age   = 85.f + rng.nextFloat()*35.f;
    f.energy    = 80.f;  f.max_energy = 100.f;
    f.health    = 100.f; f.max_health = 100.f;
    f.thirst    = 80.f;  f.max_thirst = 100.f;
    f.diet_kind = carn ? 1.f : 0.f;
    f.generation= 1;
    f.brain     = Brain::random(rng);
    fauna.push_back(f);
}

void World::update(f32 dt) {
    time_passed += dt;
    season_timer += dt;

    if (season_timer >= season_duration) {
        season_timer = 0.f;
        switch (season) {
            case Season::Spring: season=Season::Summer; break;
            case Season::Summer: season=Season::Autumn; break;
            case Season::Autumn: season=Season::Winter; break;
            case Season::Winter: season=Season::Spring; break;
        }
    }

    f32 flora_rate = 2.f;
    f32 metabolic_season = 0.85f;
    f32 thirst_season=0.7f;
    switch (season) {
        case Season::Spring: flora_rate=2.f;   metabolic_season=0.85f; thirst_season=0.7f;  break;
        case Season::Summer: flora_rate=1.f;   metabolic_season=1.25f; thirst_season=1.6f;  break;
        case Season::Autumn: flora_rate=0.5f;  metabolic_season=1.0f;  thirst_season=0.8f;  break;
        case Season::Winter: flora_rate=0.35f; metabolic_season=1.5f;  thirst_season=0.5f;  break;
    }

    flora_spawn_timer += dt;
    if (flora_spawn_timer >= flora_spawn_rate / std::max(0.01f, flora_rate)) {
        flora_spawn_timer = 0.f;
        spawnFlora();
    }

    for (auto& p : flora) {
        if (p.alive) p.growth_stage = std::min(1.f, p.growth_stage + dt*0.08f*flora_rate);
    }

    for (auto& c : fauna_grid) c.clear();
    for (auto& c : flora_grid) c.clear();
    for (usize i=0; i<flora.size(); ++i) if (flora[i].alive) flora_grid[getGridIndex(flora[i].pos)].push_back(i);
    for (usize i=0; i<fauna.size(); ++i) if (fauna[i].alive) fauna_grid[getGridIndex(fauna[i].pos)].push_back(i);

    std::vector<Fauna> babies;
    babies.reserve(16);

    for (usize i=0; i<fauna.size(); ++i) {
        Fauna& cr = fauna[i];
        if (!cr.alive) continue;
        cr.age += dt;

        if (cr.is_infected) {
            cr.infection_timer += dt;
            cr.health -= 2.5f*dt;
            if (cr.infection_timer > 20.f) {
                cr.is_infected=false; cr.infection_timer=0.f; cr.recovery_timer=18.f;
            }
        } else if (cr.recovery_timer > 0.f) {
            cr.recovery_timer -= dt;
        }

        cr.energy -= (cr.size*0.09f*metabolic_season + cr.velocity.length()*0.013f)*dt;
        cr.thirst -= cr.size*0.055f*thirst_season*dt;
        
        if (cr.thirst<=0.f) { cr.thirst=0.f; cr.health-=9.f*dt; }
        if (cr.energy<=0.f) { cr.energy=0.f; cr.health-=11.f*dt; }
        else if (cr.health<cr.max_health && cr.energy>25.f && cr.thirst>20.f) {
            cr.health = std::min(cr.max_health, cr.health+1.8f*dt);
        }

        if (cr.health<=0.f) { cr.is_infected ? stats_disease++ : stats_starved++; cr.alive=false; continue; }
        if (cr.age>=cr.max_age) { stats_old_age++; cr.alive=false; continue; }
        f32 rep_energy_req = cr.diet_kind < 0.5f ? cr.max_energy * 0.55f : cr.max_energy * 0.80f;
        f32 rep_cost       = cr.diet_kind < 0.5f ? cr.max_energy * 0.25f : cr.max_energy * 0.45f;
        if (cr.age > cr.max_age * 0.12f && cr.energy > rep_energy_req &&
                cr.health > cr.max_health * 0.50f && cr.thirst > cr.max_thirst * 0.35f &&
                !cr.is_infected)   {
            cr.energy -= rep_cost;
            stats_births++;

            Fauna baby;
            baby.pos       = cr.pos + Vec2{rng.nextFloat()*8.f-4.f, rng.nextFloat()*8.f-4.f};
            baby.energy    = rep_cost;
            baby.speed     = std::max(10.f, mutateVal(cr.speed, rng));
            baby.max_speed = std::max(20.f, mutateVal(cr.max_speed, rng));
            baby.size      = std::max(2.5f, mutateVal(cr.size, rng));
            baby.fov_radius= std::max(30.f, mutateVal(cr.fov_radius, rng));
            baby.max_age   = std::max(30.f, mutateVal(cr.max_age, rng));
            baby.max_energy= cr.max_energy; baby.energy = cr.max_energy*0.32f;
            baby.max_health= cr.max_health; baby.health = cr.max_health*0.75f;
            baby.max_thirst= cr.max_thirst; baby.thirst = cr.max_thirst*0.6f;
            baby.diet_kind = clamp(cr.diet_kind+(rng.nextFloat()*0.22f-0.11f),0.f,1.f);
            baby.generation= cr.generation+1;
            baby.brain     = cr.brain.mutated(rng);
            baby.alive     = true;
            babies.push_back(baby);
        }

        bool has_target=false, has_pred=false, has_water=false;
        Vec2 target_pos={}, pred_pos={}, water_pos={};
        Vec2 social_center={}; f32 social_count=0.f;
        f32  closest_food=cr.fov_radius, closest_pred=cr.fov_radius, closest_water=cr.fov_radius;

        for (const auto& pool : water_pools) {
            f32 d = cr.pos.distTo(pool.pos) - pool.radius;
            if (d<=0.f) { cr.thirst=std::min(cr.max_thirst, cr.thirst+35.f*dt); }
            else if (d<cr.fov_radius && d<closest_water) { closest_water=d; water_pos=pool.pos; has_water=true; }
        }

        const i32 min_c = std::max(0, static_cast<i32>((cr.pos.x-cr.fov_radius)/cell_size));
        const i32 max_c = std::min(static_cast<i32>(cols-1), static_cast<i32>((cr.pos.x+cr.fov_radius)/cell_size));
        const i32 min_r = std::max(0, static_cast<i32>((cr.pos.y-cr.fov_radius)/cell_size));
        const i32 max_r = std::min(static_cast<i32>(rows-1), static_cast<i32>((cr.pos.y+cr.fov_radius)/cell_size));

        for (i32 row=min_r; row<=max_r; ++row) {
            for (i32 col=min_c; col<=max_c; ++col) {
                usize ci = static_cast<usize>(row)*cols + static_cast<usize>(col);

                for (usize oi : fauna_grid[ci]) {
                    if (oi==i) continue;
                    Fauna& o = fauna[oi]; if (!o.alive) continue;
                    f32 d = cr.pos.distTo(o.pos); if (d>cr.fov_radius) continue;

                    if (d < cr.size+o.size+3.f) {
                        if (o.is_infected && !cr.is_infected && cr.recovery_timer<=0.f) {
                            if (rng.chance(0.007f*dt*60.f)) { cr.is_infected=true; cr.infection_timer=0.f; stats_infections_total++; }
                        }
                    }

                    if (o.size>cr.size*1.15f && o.diet_kind>0.4f) {
                        if (d<closest_pred) { closest_pred=d; pred_pos=o.pos; has_pred=true; }
                    } else if (cr.diet_kind>0.2f && cr.size>o.size*1.15f) {
                        if (d<cr.size+o.size) { cr.energy=std::min(cr.max_energy,cr.energy+o.energy*0.5f+o.size*9.f); o.alive=false; stats_eaten++; }
                        else if (d<closest_food) { closest_food=d; target_pos=o.pos; has_target=true; }
                    } else if (std::abs(cr.diet_kind-o.diet_kind)<0.3f) {
                        social_center+=o.pos; social_count+=1.f;
                    }
                }

                if (cr.diet_kind<0.75f) {
                    for (usize pi : flora_grid[ci]) {
                        Flora& pl=flora[pi]; if (!pl.alive) continue;
                        f32 d=cr.pos.distTo(pl.pos);
                        if (d<cr.size+pl.radius) { cr.energy=std::min(cr.max_energy,cr.energy+pl.nutritional_value*pl.growth_stage); pl.alive=false; }
                        else if (d<closest_food) { closest_food=d; target_pos=pl.pos; has_target=true; }
                    }
                }
            }
        }

        f32 inputs[Brain::IN]={
            1.f-(closest_food/cr.fov_radius),
            1.f-(closest_pred/cr.fov_radius),
            1.f-(clamp(closest_water,0.f,cr.fov_radius)/cr.fov_radius),
            cr.energy/cr.max_energy, cr.thirst/cr.max_thirst, cr.health/cr.max_health
        };
        f32 outs[Brain::OUT];
        cr.brain.feedForward(inputs, outs);

        Vec2 desired={};
        cr.state = FaunaState::Wandering;

        if (has_pred && outs[1]>0.22f) {
            desired += (cr.pos-pred_pos).normalized() * (cr.max_speed*outs[1]*1.3f);
            cr.state = FaunaState::Fleeing;
        }
        if (has_water && cr.thirst < cr.max_thirst * 0.75f && (outs[2] > 0.55f || cr.thirst < 25.f)) {
            f32 u = cr.thirst < 25.f ? 1.6f : outs[2];
            desired += (water_pos - cr.pos).normalized() * (cr.max_speed * u);
            if (cr.state != FaunaState::Fleeing) cr.state = FaunaState::Drinking;
        }

        else if (has_target && outs[0]>0.22f) {
            desired += (target_pos-cr.pos).normalized() * (cr.max_speed*outs[0]);
            if (cr.state!=FaunaState::Fleeing) {
                cr.state = cr.diet_kind>0.5f ? FaunaState::Hunting : FaunaState::Foraging;
            }
        }
        
        if (social_count > 0.f && outs[3] > 0.55f) {
            Vec2 avg = social_center * (1.f / social_count);
            f32 dist_to_center = cr.pos.distTo(avg);
            if (dist_to_center > cr.size * 3.0f) {
                desired += (avg - cr.pos).normalized() * (cr.max_speed * outs[3] * 0.45f);
                if (cr.state == FaunaState::Wandering) cr.state = FaunaState::Socializing;
            }
        }

        desired += Vec2{rng.nextFloat()*2.f-1.f, rng.nextFloat()*2.f-1.f}*(cr.max_speed*outs[4]);

        f32 age_fac = std::max(0.4f,1.f-(cr.age/cr.max_age)*0.55f);
        f32 eff_spd = cr.max_speed*age_fac*(cr.is_infected?0.65f:1.f)*((cr.energy<15.f||cr.thirst<12.f)?1.3f:1.f);

        cr.velocity += (desired.normalized()*eff_spd - cr.velocity)*(dt*4.5f);
        if (cr.velocity.length()>eff_spd) cr.velocity=cr.velocity.normalized()*eff_spd;

        cr.pos += cr.velocity*dt;
        if (cr.pos.x<0.f)    {cr.pos.x=0.f;    cr.velocity.x*=-1.f;}
        if (cr.pos.x>width)  {cr.pos.x=width;  cr.velocity.x*=-1.f;}
        if (cr.pos.y<0.f)    {cr.pos.y=0.f;    cr.velocity.y*=-1.f;}
        if (cr.pos.y>height) {cr.pos.y=height; cr.velocity.y*=-1.f;}
    }

    flora.erase(std::remove_if(flora.begin(), flora.end(), [](const Flora& p){return !p.alive;}), flora.end());
    fauna.erase(std::remove_if(fauna.begin(), fauna.end(), [](const Fauna& f){return !f.alive;}), fauna.end());
    for (auto& b : babies) fauna.push_back(b);

    pop_hist_timer += dt;
    if (pop_hist_timer >= 0.5f) {
        pop_hist_timer = 0.f;
        u16 herb=0, carn=0,omni=0;
        for (const auto& cr : fauna) if (cr.alive) {
            if      (cr.diet_kind<0.35f) herb=static_cast<u16>(std::min(static_cast<i32>(herb)+1,65535));
            else if (cr.diet_kind>0.65f) carn=static_cast<u16>(std::min(static_cast<i32>(carn)+1,65535));
            else                         omni = static_cast<u16>(std::min(static_cast<i32>(omni)+1, 65535));
        }
        pop_hist_herb[pop_hist_idx] = herb; 
        pop_hist_carn[pop_hist_idx] = carn;
        pop_hist_omni[pop_hist_idx] = omni;
        pop_hist_idx=(pop_hist_idx+1)%HIST_LEN;
    }
}

void World::draw() const {
    const i32 TILE = 40;
    Color tile_lo = {22, 32, 28, 255};
    Color tile_hi = {35, 52, 42, 255};
    switch (season) {
        case Season::Spring:
            tile_lo = {22, 32, 28, 255};
            tile_hi = {35, 52, 42, 255};
            break;
        case Season::Summer:
            tile_lo = {20, 30, 28, 255};
            tile_hi = {32, 48, 44, 255};
            break;
        case Season::Autumn:
            tile_lo = {30, 24, 20, 255};
            tile_hi = {52, 40, 28, 255};
            break;
        case Season::Winter:
            tile_lo = {20, 20, 30, 255};
            tile_hi = {34, 34, 52, 255};
            break;
    }
    for (i32 ty=0; ty*TILE<static_cast<i32>(height); ++ty)
        for (i32 tx=0; tx*TILE<static_cast<i32>(width); ++tx)
            DrawRectangle(tx*TILE, ty*TILE, TILE, TILE, ctp::lerpC(tile_lo, tile_hi, terrainHash(tx, ty)));

    for (const auto& pool : water_pools) {
        DrawCircleV({pool.pos.x+3.f,pool.pos.y+3.f}, pool.radius, ctp::withAlpha(ctp::Crust, 90));
        DrawCircleV(toRl(pool.pos), pool.radius,        ctp::withAlpha(ctp::Blue,     200));
        DrawCircleV(toRl(pool.pos), pool.radius*0.68f,  ctp::withAlpha(ctp::Sapphire, 190));
        DrawCircleV(toRl(pool.pos), pool.radius*0.36f,  ctp::withAlpha(ctp::Sky,      160));
        DrawCircleV(toRl(pool.pos), pool.radius*0.14f,  ctp::withAlpha(ctp::Teal,     100));
        DrawCircleLinesV(toRl(pool.pos), pool.radius,   ctp::withAlpha(ctp::Teal,      70));
    }

    const Color flora_sprout = ctp::withAlpha(ctp::Mantle, 255);
    Color flora_mature = ctp::Green;
    switch (season) {
        case Season::Spring: flora_mature = ctp::Green;   break;
        case Season::Summer: flora_mature = ctp::Teal;    break;
        case Season::Autumn: flora_mature = ctp::Peach;   break;
        case Season::Winter: flora_mature = ctp::Surface2;break;
    }
    for (const auto& plant : flora) {
        if (!plant.alive) continue;
        const f32  r    = plant.radius * (0.25f + 0.75f*plant.growth_stage);
        const Color leaf = ctp::lerpC(flora_sprout, flora_mature, plant.growth_stage);
        DrawCircleV({plant.pos.x+1.5f,plant.pos.y+1.5f}, r, ctp::withAlpha(ctp::Crust,50));
        DrawCircleV(toRl(plant.pos), r, leaf);
        if (r > 3.5f) DrawCircleV(toRl(plant.pos), r*0.38f, ctp::withAlpha(ctp::Yellow, 160));
    }

    for (const auto& cr : fauna) {
        if (!cr.alive) continue;

        Color body = ctp::lerpC(ctp::Sky, ctp::Red, cr.diet_kind);
        if (cr.is_infected) body = ctp::lerpC(body, ctp::Yellow, 0.55f);

        DrawCircleV({cr.pos.x+2.5f,cr.pos.y+2.5f}, cr.size, ctp::withAlpha(ctp::Crust,60));
        DrawCircleV(toRl(cr.pos), cr.size+1.4f, ctp::withAlpha(ctp::Crust, 210));
        DrawCircleV(toRl(cr.pos), cr.size, body);

        const f32 vitality = (cr.health/cr.max_health)*0.5f + (cr.energy/cr.max_energy)*0.5f;
        DrawCircleV(toRl(cr.pos), cr.size*0.48f, ctp::lerpC(ctp::withAlpha(ctp::Red,190), ctp::withAlpha(ctp::Rosewater,170), vitality));

        if (cr.thirst < cr.max_thirst*0.25f)
            DrawCircleLinesV(toRl(cr.pos), cr.size+2.8f, ctp::withAlpha(ctp::Sapphire, 210));

        const Vec2 nose = cr.pos + cr.velocity.normalized()*(cr.size+2.8f);
        DrawLineEx(toRl(cr.pos), toRl(nose), 2.5f, ctp::withAlpha(ctp::Crust, 220));

        if (cr.is_infected) {
            Vec2 dot = cr.pos + Vec2{cr.size*0.65f, -cr.size*0.65f};
            DrawCircleV(toRl(dot), 3.5f, ctp::Red);
        }

        if (cr.state == FaunaState::Socializing)
            DrawCircleLinesV(toRl(cr.pos), cr.size+4.f, ctp::withAlpha(ctp::Green, 110));
    }
}

void World::drawUI(i32 screen_width, f32 time_scale,const Font& font) const {
    const i32 sx  = static_cast<i32>(width);
    const i32 pw  = screen_width - sx;
    const i32 sh  = static_cast<i32>(height);
    const i32 pad = sx + 10;
    auto drawText = [&](const char* text, i32 x, i32 y, f32 size, Color col) {
        DrawTextEx(font, text, {static_cast<f32>(x), static_cast<f32>(y)}, size, 1.02f, col);
    };

    DrawRectangle(sx, 0, pw, sh, ctp::Base);
    DrawLine(sx, 0, sx, sh, ctp::Surface2);

    const char* season_name = "+ SPRING";
    Color season_col = ctp::Green;
    switch (season) {
        case Season::Spring: season_name="+ SPRING"; season_col=ctp::Green;    break;
        case Season::Summer: season_name="+ SUMMER"; season_col=ctp::Yellow;   break;
        case Season::Autumn: season_name="+ AUTUMN"; season_col=ctp::Peach;    break;
        case Season::Winter: season_name="+ WINTER"; season_col=ctp::Lavender; break;
    }

    const i32 bar_w = pw - 20;
    DrawRectangle(pad, 10, bar_w, 6, ctp::Surface0);
    DrawRectangle(pad, 10, static_cast<i32>(bar_w*season_timer/season_duration), 6, season_col);
    DrawRectangleLines(pad, 10, bar_w, 6, ctp::Surface1);

    drawText(season_name, pad, 23, 27, season_col);
    drawText(TextFormat("T=%.0fs  FPS:%d  [%.0fx]", time_passed, GetFPS(), time_scale), pad, 50, 14, ctp::Overlay1);

    i32 infected_n=0;
    f32 h_n=0,c_n=0,o_n=0,h_spd=0,c_spd=0,h_fov=0,c_fov=0,h_sz=0,c_sz=0;
    u32 h_gen=0,c_gen=0,max_gen=0;

    for (const auto& cr : fauna) {
        if (!cr.alive) continue;
        if (cr.is_infected) infected_n++;
        if (cr.generation>max_gen) max_gen=cr.generation;
        if (cr.diet_kind<0.35f) {
            h_n++;h_spd+=cr.max_speed;h_fov+=cr.fov_radius;h_sz+=cr.size;
            if (cr.generation>h_gen) h_gen=cr.generation;
        } else if (cr.diet_kind>0.65f) {
            c_n++;c_spd+=cr.max_speed;c_fov+=cr.fov_radius;c_sz+=cr.size;
            if (cr.generation>c_gen) c_gen=cr.generation;
        } else o_n++;
    }
    
    f32 avg_h_spd=h_n>0?h_spd/h_n:0, avg_c_spd=c_n>0?c_spd/c_n:0;
    f32 avg_h_fov=h_n>0?h_fov/h_n:0, avg_c_fov=c_n>0?c_fov/c_n:0;
    f32 avg_h_sz =h_n>0?h_sz /h_n:0, avg_c_sz =c_n>0?c_sz /c_n:0;

    i32 y = 73;
    const i32 lh = 18;

    auto section = [&](const char* title) {
        drawText(title, pad, y, 22, ctp::Mauve);
        DrawLine(pad, y+16, sx+pw-10, y+16, ctp::Surface1);
        y += 21;
    };

    section("POPULATION");
    drawText(TextFormat("Flora       %0.3d",static_cast<i32>(flora.size())), pad,y,18,ctp::Green);    y+=lh;
    drawText(TextFormat("Herbivores  %0.3d",static_cast<i32>(h_n)),          pad,y,18,ctp::Sky);      y+=lh;
    drawText(TextFormat("Omnivores   %0.3d",static_cast<i32>(o_n)),          pad,y,18,ctp::Mauve);    y+=lh;
    drawText(TextFormat("Carnivores  %0.3d",static_cast<i32>(c_n)),          pad,y,18,ctp::Red);      y+=lh;
    drawText(TextFormat("Infected    %0.3d",infected_n),                     pad,y,18,ctp::Yellow);   y+=lh;
    drawText(TextFormat("Births      %0.3d",static_cast<i32>(stats_births)), pad,y,18,ctp::Overlay1); y+=lh+6;

    section("MORTALITY");
    drawText(TextFormat("Starved     %0.3d",static_cast<i32>(stats_starved)),          pad,y,18,ctp::Subtext1); y+=lh;
    drawText(TextFormat("Hunted      %0.3d",static_cast<i32>(stats_eaten)),            pad,y,18,ctp::Maroon);   y+=lh;
    drawText(TextFormat("Old Age     %0.3d",static_cast<i32>(stats_old_age)),          pad,y,18,ctp::Blue);     y+=lh;
    drawText(TextFormat("Disease     %0.3d",static_cast<i32>(stats_disease)),          pad,y,18,ctp::Peach);    y+=lh;
    drawText(TextFormat("Infections  %0.3d",static_cast<i32>(stats_infections_total)), pad,y,18,ctp::Overlay1); y+=lh+6;

    section("EVOLUTION");
    drawText(TextFormat("Generation  %d", max_gen),                         pad,y,18,ctp::Lavender); y+=lh;
    drawText("              Herb   Carn",                                   pad,y,16,ctp::Overlay1); y+=15;
    drawText(TextFormat("Speed      %5.1f  %5.1f",avg_h_spd,avg_c_spd),   pad,y,17,ctp::Text);     y+=lh;
    drawText(TextFormat("Sight      %5.1f  %5.1f",avg_h_fov,avg_c_fov),   pad,y,17,ctp::Text);     y+=lh;
    drawText(TextFormat("Size       %5.1f  %5.1f",avg_h_sz, avg_c_sz),    pad,y,17,ctp::Text);     y+=lh;
    drawText(TextFormat("Gen        %5d  %5d",    h_gen,    c_gen),        pad,y,17,ctp::Text);     y+=lh+8;

    section("POPULATION GRAPH");

    const i32 gx=sx+5, gw=pw-10, gh=110;
    DrawRectangle(gx, y, gw, gh, ctp::Mantle);
    DrawRectangleLines(gx, y, gw, gh, ctp::Surface1);
    
    for (i32 gi=1; gi<5; ++gi) {
        DrawLine(gx, y+gi*(gh/5), gx+gw, y+gi*(gh/5), ctp::Surface0);
    }

    u16 max_val=10;
    for (usize hi=0;hi<HIST_LEN;++hi) {
        if (pop_hist_herb[hi] > max_val) max_val=pop_hist_herb[hi];
        if (pop_hist_carn[hi] > max_val) max_val=pop_hist_carn[hi];
        if (pop_hist_omni[hi] > max_val) max_val = pop_hist_omni[hi];
    }
    const f32 mf=static_cast<f32>(max_val), gw_f=static_cast<f32>(gw), gh_f=static_cast<f32>(gh);

    auto drawHistLine = [&](const u16* hist, Color col) {
        i32 px=gx, py=y+gh;
        for (usize hi=0;hi<HIST_LEN;++hi) {
            usize idx=(pop_hist_idx+hi)%HIST_LEN;
            i32 xi=gx+static_cast<i32>(static_cast<f32>(hi)/static_cast<f32>(HIST_LEN)*gw_f);
            i32 yi=y+gh-static_cast<i32>(static_cast<f32>(hist[idx])/mf*gh_f);
            if (hi>0) DrawLine(px,py,xi,yi,col);
            px=xi; py=yi;
        }
    };
    
    drawHistLine(pop_hist_herb, ctp::withAlpha(ctp::Sky, 220));
    drawHistLine(pop_hist_omni, ctp::withAlpha(ctp::Mauve, 220));
    drawHistLine(pop_hist_carn, ctp::withAlpha(ctp::Red, 220));

    DrawRectangle(gx+4,  y+4, 12, 4, ctp::Sky);
    drawText("Herb", gx+19, y+2, 16, ctp::Sky);
    DrawRectangle(gx+62, y+4, 12, 4, ctp::Mauve);
    drawText("Omni", gx+77, y+2, 16, ctp::Mauve);
    DrawRectangle(gx+125, y+4, 12, 4, ctp::Red);
    drawText("Carn", gx+140, y+2, 16, ctp::Red);

    drawText(TextFormat("pk %d", max_val), gx+4, y+gh-13, 10, ctp::Overlay1);
    y += gh + 8;

    DrawLine(pad, y, sx+pw-10, y, ctp::Surface1); y += 6;
    DrawRectangle(pad, y+2, 8, 8, ctp::Red);
    drawText(" dot = infected",  pad+9, y, 17, ctp::Overlay2); y+=15;
    DrawRectangle(pad, y+2, 8, 8, ctp::Sapphire);
    drawText(" ring = thirsty",  pad+9, y, 17, ctp::Overlay2); y+=15;
    DrawRectangle(pad, y+2, 8, 8, ctp::Green);
    drawText(" ring = herding",  pad+9, y, 17, ctp::Overlay2);
}
