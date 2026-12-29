#pragma once

#include <cmath>

#include "math/host_device.h"

// Used for positions, directions and RGB colors alike.
struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

PT_HD inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
PT_HD inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
PT_HD inline Vec3 operator-(Vec3 a) { return {-a.x, -a.y, -a.z}; }
PT_HD inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
PT_HD inline Vec3 operator*(float s, Vec3 a) { return a * s; }
PT_HD inline Vec3 operator/(Vec3 a, float s) { return a * (1.0f / s); }

// Component-wise product: how a surface color filters light.
PT_HD inline Vec3 operator*(Vec3 a, Vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }

PT_HD inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

PT_HD inline Vec3 cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

PT_HD inline float length(Vec3 a) { return std::sqrt(dot(a, a)); }
PT_HD inline Vec3 normalize(Vec3 a) { return a / length(a); }

PT_HD inline float max_component(Vec3 a) { return std::fmax(a.x, std::fmax(a.y, a.z)); }
