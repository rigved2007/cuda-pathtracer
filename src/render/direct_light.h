#pragma once

#include "math/sampling.h"
#include "scene/scene.h"

// A ray that starts or ends on a surface must not hit that surface itself, but
// rounding can place the hit slightly before or after the exact spot. Without this
// margin, surfaces would block themselves at random and look too dark.
constexpr float kRayMinDistance = 1e-4f;
constexpr float kRayMaxDistance = 1e30f;

// A random point on a lamp, with what is needed to compute the light it sends.
struct LampPoint {
    Vec3 point;
    Vec3 normal;
    Vec3 color;
    float area = 0.0f;  // Of the whole lamp.
};

template <typename Rng>
PT_HD LampPoint sample_sphere_lamp(const SceneView& scene, const Sphere& sphere, Rng& rng) {
    LampPoint lamp;
    lamp.normal = sample_unit_sphere_surface(rng);
    lamp.point = sphere.center + lamp.normal * sphere.radius;
    lamp.color = scene.materials[sphere.material].color;
    lamp.area = 4.0f * kPi * sphere.radius * sphere.radius;
    return lamp;
}

template <typename Rng>
PT_HD LampPoint sample_triangle_lamp(const SceneView& scene, const Triangle& triangle, Rng& rng) {
    // The cross product of two edges is perpendicular to the triangle, and its
    // length is twice the triangle's area.
    const Vec3 perpendicular = cross(triangle.v1 - triangle.v0, triangle.v2 - triangle.v0);
    const float twice_area = length(perpendicular);
    LampPoint lamp;
    lamp.normal = perpendicular / twice_area;
    lamp.point = sample_triangle(triangle.v0, triangle.v1, triangle.v2, rng);
    lamp.color = scene.materials[triangle.material].color;
    lamp.area = 0.5f * twice_area;
    return lamp;
}

// Every lamp is equally likely to be picked.
template <typename Rng>
PT_HD LampPoint sample_random_lamp(const SceneView& scene, Rng& rng) {
    int pick = static_cast<int>(rng.next_float() * scene.lamp_count);
    if (pick == scene.lamp_count) --pick;  // Rounding could reach the end of the list.
    const Lamp& lamp = scene.lamps[pick];
    if (lamp.is_sphere) return sample_sphere_lamp(scene, scene.spheres[lamp.index], rng);
    return sample_triangle_lamp(scene, scene.triangles[lamp.index], rng);
}

// CORE: the light a matte surface point receives straight from the lamps and
// sends on along the path, estimated with one shadow ray.
template <typename Rng>
PT_HD Vec3 sample_direct_light(const SceneView& scene, const Hit& hit, Vec3 surface_color,
                               Rng& rng, int* ray_count) {
    const Vec3 black = {0.0f, 0.0f, 0.0f};

    // 1. Pick a random lamp, then a random point on it.
    const LampPoint lamp = sample_random_lamp(scene, rng);

    // 2. Direction and distance from the hit to that point.
    const Vec3 to_lamp = lamp.point - hit.point;
    const float distance = length(to_lamp);
    if (distance <= 2.0f * kRayMinDistance) return black;  // Touching: no room for a ray.
    const Vec3 direction = to_lamp / distance;

    // 3. No light if it would have to pass through the matte surface. Lamps glow on
    //    both sides, so which way the lamp faces makes no difference.
    const float cos_surface = dot(hit.normal, direction);
    const float cos_lamp = std::fabs(dot(lamp.normal, direction));
    if (cos_surface <= 0.0f) return black;

    // 4. No light if something is in the way. The ray stops just short of the lamp,
    //    because the lamp itself would otherwise count as a blocker.
    ++*ray_count;
    const Ray shadow_ray = {hit.point, direction};
    if (is_blocked(scene, shadow_ray, kRayMinDistance, distance - kRayMinDistance)) return black;

    // 5. The part of the surface's view that the lamp fills replaces the chance a
    //    random bounce had of hitting it. Scaling by the number of lamps makes up
    //    for having looked at only one of them.
    const float apparent_size = cos_surface * cos_lamp * lamp.area / (distance * distance);
    return (surface_color / kPi) * lamp.color * (apparent_size * scene.lamp_count);
}
