#pragma once

#include <cmath>

#include "geometry/ray.h"

struct Sphere {
    Vec3 center;
    float radius = 1.0f;
    int material = -1;
};

// Finds the nearest hit with t_min < t < t_max.
//
// Substituting the ray into |p - center|^2 = radius^2 gives a quadratic in t:
//     t^2 + 2*b*t + c = 0,   b = dot(oc, d),   c = |oc|^2 - radius^2
// where oc runs from the center to the ray origin. Its two roots are where the
// ray enters and leaves the sphere.
PT_HD inline bool intersect_sphere(const Sphere& sphere, const Ray& ray, float t_min, float t_max,
                                   Hit* hit) {
    const Vec3 oc = ray.origin - sphere.center;
    const float b = dot(oc, ray.direction);
    const float c = dot(oc, oc) - sphere.radius * sphere.radius;
    const float discriminant = b * b - c;
    if (discriminant < 0.0f) return false;

    const float root = std::sqrt(discriminant);
    float t = -b - root;  // Entry point.
    if (t <= t_min || t >= t_max) {
        t = -b + root;  // Exit point: the one we see from inside the sphere.
        if (t <= t_min || t >= t_max) return false;
    }

    const Vec3 outward_normal = (ray.at(t) - sphere.center) / sphere.radius;
    *hit = make_hit(ray, t, outward_normal, sphere.material);
    return true;
}
