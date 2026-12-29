#pragma once

#include <cmath>

#include "geometry/ray.h"

struct Triangle {
    Vec3 v0;
    Vec3 v1;
    Vec3 v2;
    int material = -1;
};

// CORE: Möller–Trumbore ray/triangle intersection (1997).
//
// Any point in the triangle's plane can be written as
//     p = w*v0 + u*v1 + v*v2,   with w + u + v = 1.
// The point is inside the triangle when no weight is negative. Setting p equal
// to origin + t*direction gives three equations (x, y, z) in three unknowns
// (t, u, v), which are solved below with Cramer's rule.
PT_HD inline bool intersect_triangle(const Triangle& triangle, const Ray& ray, float t_min,
                                     float t_max, Hit* hit) {
    const Vec3 edge1 = triangle.v1 - triangle.v0;
    const Vec3 edge2 = triangle.v2 - triangle.v0;

    // The determinant is zero when the ray runs parallel to the triangle's plane.
    // Its sign only says which side we came from, and both sides are visible.
    const Vec3 p = cross(ray.direction, edge2);
    const float determinant = dot(edge1, p);
    if (std::fabs(determinant) < 1e-12f) return false;
    const float inv_determinant = 1.0f / determinant;

    const Vec3 to_origin = ray.origin - triangle.v0;
    const float u = dot(to_origin, p) * inv_determinant;
    if (u < 0.0f || u > 1.0f) return false;

    const Vec3 q = cross(to_origin, edge1);
    const float v = dot(ray.direction, q) * inv_determinant;
    if (v < 0.0f || v > 1.0f) return false;

    const float w = 1 - u - v;
    if (w < 0.0f || w > 1.0f) return false;

    const float t = dot(edge2, q) * inv_determinant;
    if (t <= t_min || t >= t_max) return false;

    *hit = make_hit(ray, t, normalize(cross(edge1, edge2)), triangle.material);
    return true;
}
