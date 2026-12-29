#pragma once

#include <cmath>

#include "scene/scene.h"

// A bounce starts exactly on a surface, and rounding can put it slightly below.
// Without a minimum distance the ray would hit the surface it just left, which
// shows up as dark speckles ("shadow acne").
constexpr float kRayMinDistance = 1e-4f;
constexpr float kRayMaxDistance = 1e30f;

// The first bounces carry most of the image, so never cut those short.
constexpr int kRouletteStartBounce = 3;

// Roulette ends practically every path long before this. It is only a guarantee
// that the loop is finite.
constexpr int kMaxBounces = 256;

struct PathResult {
    Vec3 color;
    int ray_count = 0;  // For measuring speed in rays per second.
};

// Russian roulette: randomly ends paths that carry little light. Survivors are
// scaled up by 1/p, which keeps the average correct: p * (x/p) + (1-p) * 0 = x.
// Returns false if the path ends.
template <typename Rng>
PT_HD bool survive_roulette(Vec3* throughput, Rng& rng) {
    const float survival =
        std::fmin(0.95f, std::fmax(0.05f, max_component(*throughput)));
    if (rng.next_float() >= survival) return false;
    *throughput = *throughput / survival;
    return true;
}

// CORE: follows one light path backwards, from the camera until it reaches a
// light, escapes the scene, is absorbed, or loses at Russian roulette.
//
// The state carried between bounces is `ray` (where the path is and where it is
// heading) and `throughput` (the fraction of light that survives the trip back to
// the camera along the bounces so far).
template <typename Rng>
PT_HD PathResult trace_path(const SceneView& scene, Ray ray, Rng& rng) {
    const Vec3 black = {0.0f, 0.0f, 0.0f};
    Vec3 throughput = {1.0f, 1.0f, 1.0f};
    int ray_count = 0;

    for (int bounce = 0; bounce < kMaxBounces; ++bounce) {
        Hit hit;
        ++ray_count;
        if (!intersect_scene(scene, ray, kRayMinDistance, kRayMaxDistance, &hit)) {
            return {black, ray_count};
        }

        const Material& material = scene.materials[hit.material];
        if (material.type == MaterialType::Emissive) {
            return {throughput * material.color, ray_count};
        }

        Scatter scatter;
        if (!scatter_ray(material, ray.direction, hit, rng, &scatter)) {
            return {black, ray_count};
        }
        throughput = throughput * scatter.color;
        ray = {hit.point, scatter.direction};

        if (bounce >= kRouletteStartBounce && !survive_roulette(&throughput, rng)) {
            return {black, ray_count};
        }
    }
    return {black, ray_count};
}
