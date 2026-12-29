#pragma once

#include <cmath>

#include "geometry/ray.h"
#include "math/sampling.h"

// A pinhole camera: every ray starts at one point, so everything is in focus.
//
// Picture a window one unit in front of the camera. `lower_left` points at its
// corner, and `horizontal` and `vertical` run along its full width and height.
struct Camera {
    Vec3 origin;
    Vec3 lower_left;
    Vec3 horizontal;
    Vec3 vertical;

    // u and v run from 0 to 1, left to right and bottom to top.
    PT_HD Ray make_ray(float u, float v) const {
        return {origin, normalize(lower_left + horizontal * u + vertical * v)};
    }
};

inline Camera make_camera(Vec3 from, Vec3 at, Vec3 up, float vertical_fov_degrees, float aspect) {
    const Vec3 forward = normalize(at - from);
    const Vec3 right = normalize(cross(forward, up));
    const Vec3 true_up = cross(right, forward);

    const float half_height = std::tan(vertical_fov_degrees * kPi / 360.0f);
    const float half_width = half_height * aspect;

    Camera camera;
    camera.origin = from;
    camera.horizontal = right * (2.0f * half_width);
    camera.vertical = true_up * (2.0f * half_height);
    camera.lower_left = forward - right * half_width - true_up * half_height;
    return camera;
}
