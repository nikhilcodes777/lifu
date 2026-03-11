#pragma once

#include "common.hpp"

enum class Season     { Spring, Summer, Autumn, Winter };
enum class FaunaState { Wandering, Foraging, Hunting, Fleeing, Drinking, Socializing };

struct Brain {
    static constexpr i32 IN  = 6;
    static constexpr i32 HID = 8;
    static constexpr i32 OUT = 5;

    f32 weights_ih[IN][HID];
    f32 bias_h[HID];
    f32 weights_ho[HID][OUT];
    f32 bias_o[OUT];

    static Brain random(Rng& rng);
    Brain mutated(Rng& rng) const;
    void feedForward(const f32 inputs[IN], f32 outputs[OUT]) const;
};

struct WaterPool { 
    Vec2 pos; 
    f32 radius = 0.f; 
};

struct Flora {
    Vec2 pos;
    f32 nutritional_value = 0.f;
    f32 radius            = 0.f;
    bool alive            = true;
    f32 growth_stage      = 0.f;
};

struct Fauna {
    Vec2 pos, velocity;
    f32 speed=0, max_speed=0, size=0, fov_radius=0;
    FaunaState state      = FaunaState::Wandering;
    bool alive            = true;
    f32 age=0, max_age=0;
    f32 energy=0, max_energy=0;
    f32 health=0, max_health=0;
    f32 thirst=0, max_thirst=0;
    bool is_infected      = false;
    f32 infection_timer = 0, recovery_timer = 0;
    f32 diet_kind         = 0;
    u32 generation        = 1;
    Brain brain;
};
