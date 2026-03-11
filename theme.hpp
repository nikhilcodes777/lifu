#pragma once

#include <raylib.h>
#include "common.hpp"

namespace ctp {
    inline constexpr Color Rosewater = {245, 224, 220, 255};
    inline constexpr Color Pink      = {245, 194, 231, 255};
    inline constexpr Color Mauve     = {203, 166, 247, 255};
    inline constexpr Color Red       = {243, 139, 168, 255};
    inline constexpr Color Maroon    = {235, 160, 172, 255};
    inline constexpr Color Peach     = {250, 179, 135, 255};
    inline constexpr Color Yellow    = {249, 226, 175, 255};
    inline constexpr Color Green     = {166, 227, 161, 255};
    inline constexpr Color Teal      = {148, 226, 213, 255};
    inline constexpr Color Sky       = {137, 220, 235, 255};
    inline constexpr Color Sapphire  = {116, 199, 236, 255};
    inline constexpr Color Blue      = {137, 180, 250, 255};
    inline constexpr Color Lavender  = {180, 190, 254, 255};

    inline constexpr Color Text      = {205, 214, 244, 255};
    inline constexpr Color Subtext1  = {186, 194, 222, 255};
    inline constexpr Color Subtext0  = {166, 173, 200, 255};
    inline constexpr Color Overlay2  = {147, 153, 178, 255};
    inline constexpr Color Overlay1  = {127, 132, 156, 255};
    inline constexpr Color Overlay0  = {108, 112, 134, 255};

    inline constexpr Color Surface2  = { 88,  91, 112, 255};
    inline constexpr Color Surface1  = { 69,  71,  90, 255};
    inline constexpr Color Surface0  = { 49,  50,  68, 255};
    inline constexpr Color Base      = { 30,  30,  46, 255};
    inline constexpr Color Mantle    = { 24,  24,  37, 255};
    inline constexpr Color Crust     = { 17,  17,  27, 255};

    inline constexpr Color withAlpha(Color c, u8 a) {
        return {c.r, c.g, c.b, a};
    }

    inline Color lerpC(Color a, Color b, f32 t) {
        t = clamp(t, 0.f, 1.f);
        return Color{
            (u8)(a.r + t * (f32)(b.r - a.r)),
            (u8)(a.g + t * (f32)(b.g - a.g)),
            (u8)(a.b + t * (f32)(b.b - a.b)),
            (u8)(a.a + t * (f32)(b.a - a.a))
        };
    }
}
