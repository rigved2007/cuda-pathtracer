#pragma once

#include <cmath>

#include "math/host_device.h"
#include "math/vec3.h"

constexpr float kPi = 3.14159265358979323846f;

// A direction picked uniformly from all directions (a point on the unit sphere).
// Archimedes: on a sphere, height is uniformly distributed, so choosing a
// uniform z and a uniform angle covers the surface evenly.
template <typename Rng>
PT_HD Vec3 sample_unit_sphere_surface(Rng& rng) {
    const float z = 1.0f - 2.0f * rng.next_float();
    const float angle = 2.0f * kPi * rng.next_float();
    const float radius = std::sqrt(std::fmax(0.0f, 1.0f - z * z));
    return {radius * std::cos(angle), radius * std::sin(angle), z};
}

// A point picked uniformly from a triangle. The square root is needed because the
// triangle gets narrower toward v0: without it, points would crowd that corner.
template <typename Rng>
PT_HD Vec3 sample_triangle(Vec3 v0, Vec3 v1, Vec3 v2, Rng& rng) {
    const float root = std::sqrt(rng.next_float());
    const float split = rng.next_float();
    return v0 * (1.0f - root) + v1 * (root * (1.0f - split)) + v2 * (root * split);
}

// A direction in the hemisphere around `normal`, with probability density
// cos(theta) / pi: more samples near the normal, fewer near the horizon.
// Adding a random unit vector to the normal gives exactly this distribution.
template <typename Rng>
PT_HD Vec3 sample_cosine_hemisphere(Vec3 normal, Rng& rng) {
    const Vec3 direction = normal + sample_unit_sphere_surface(rng);
    // If the random vector almost cancels the normal, the sum has no usable
    // direction and normalizing it would divide by zero.
    if (dot(direction, direction) < 1e-12f) return normal;
    return normalize(direction);
}
