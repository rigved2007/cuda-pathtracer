#pragma once

#include <cmath>

#include "render/direct_light.h"
#include "scene/scene.h"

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
// The state carried between bounces:
//   ray          where the path is and where it is heading
//   throughput   fraction of light that survives the trip back to the camera
//   radiance     light collected so far
//   count_lamps  whether running into a lamp adds its light. After a matte bounce
//                it must not, because the shadow ray has already added it.
//
// With shadow_rays off, light is only found by running into lamps. That is slower
// to converge but simpler, so it serves as a check on the shadow rays.
template <typename Rng>
PT_HD PathResult trace_path(const SceneView& scene, Ray ray, bool shadow_rays, Rng& rng) {
    Vec3 throughput = {1.0f, 1.0f, 1.0f};
    Vec3 radiance = {0.0f, 0.0f, 0.0f};
    bool count_lamps = true;
    int ray_count = 0;

    for (int bounce = 0; bounce < kMaxBounces; ++bounce) {
        Hit hit;
        ++ray_count;
        if (!intersect_scene(scene, ray, kRayMinDistance, kRayMaxDistance, &hit)) break;

        const Material& material = scene.materials[hit.material];
        if (material.type == MaterialType::Emissive) {
            if (count_lamps) radiance = radiance + throughput * material.color;
            break;
        }

        // Metal and glass send light in one particular direction, and a random point
        // on a lamp is never exactly there. Only matte surfaces use shadow rays.
        const bool use_shadow_ray =
            shadow_rays && material.type == MaterialType::Lambertian && scene.lamp_count > 0;
        if (use_shadow_ray) {
            const Vec3 light = sample_direct_light(scene, hit, material.color, rng, &ray_count);
            radiance = radiance + throughput * light;
        }
        count_lamps = !use_shadow_ray;

        Scatter scatter;
        if (!scatter_ray(material, ray.direction, hit, rng, &scatter)) break;
        throughput = throughput * scatter.color;
        ray = {hit.point, scatter.direction};

        if (bounce >= kRouletteStartBounce && !survive_roulette(&throughput, rng)) break;
    }
    return {radiance, ray_count};
}
