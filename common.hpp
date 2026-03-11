#pragma once

#include <cstdint>
#include <cstddef>
#include <cmath>
#include <algorithm>
#include <random>
#include <chrono>

using i8    = int8_t;
using i16   = int16_t;
using i32   = int32_t;
using i64   = int64_t;
using u8    = uint8_t;
using u16   = uint16_t;
using u32   = uint32_t;
using u64   = uint64_t;
using f32   = float;
using f64   = double;
using usize = size_t;
using isize = ptrdiff_t;

namespace constants {
    inline constexpr f32 TWO_PI = 2.f * M_PI;
}

template<typename T> inline T clamp(T v, T lo, T hi) { return std::clamp(v, lo, hi); }
inline f32 sigmoidF(f32 x) { return 1.f / (1.f + std::exp(-x)); }
inline f32 leakyreluF(f32 x) { return x>0.f ? 0.01 * x : 0.f; }

struct Vec2 {
    f32 x = 0.f, y = 0.f;

    Vec2() = default;
    constexpr Vec2(f32 x, f32 y) : x(x), y(y) {}

    Vec2  operator+ (Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2  operator- (Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2  operator* (f32  s) const { return {x * s,   y * s  }; }
    Vec2  operator/ (f32  s) const { return {x / s,   y / s  }; }
    Vec2& operator+=(Vec2 o)       { x += o.x; y += o.y; return *this; }
    Vec2& operator-=(Vec2 o)       { x -= o.x; y -= o.y; return *this; }
    
    f32 lengthSq() const { return x*x + y*y; }
    f32 length()   const { return std::sqrt(x*x + y*y); }

    Vec2 normalized() const {
        f32 len = length();
        return len > 0.0001f ? Vec2{x / len, y / len} : Vec2{0.f, 0.f};
    }

    f32 distTo(Vec2 o) const { return (*this - o).length(); }
};

inline Vec2 operator*(f32 s, Vec2 v) { return v * s; }

struct Rng {
    std::mt19937_64 engine;

    explicit Rng(u64 seed = 42) : engine(seed) {}

    f32 nextFloat() { return std::uniform_real_distribution<f32>(0.f, 1.f)(engine); }
    u32 nextUInt(u32 max) { return std::uniform_int_distribution<u32>(0, max - 1)(engine); }
    bool chance(f32 p) { return nextFloat() < p; }

    static u64 timeSeed() {
        return static_cast<u64>(std::chrono::steady_clock::now().time_since_epoch().count());
    }
};

inline f32 mutateVal(f32 v, Rng& rng) { return v * (0.85f + rng.nextFloat() * 0.3f); }

inline f32 terrainHash(i32 x, i32 y) {
    u32 h = static_cast<u32>(x) * 374761393u + static_cast<u32>(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<f32>(h & 0xFF) / 255.f;
}
