#pragma once

#include "math/host_device.h"
#include "math/vec3.h"

struct Ray {
    Vec3 origin;
    Vec3 direction;  // Always unit length, so the parameter t is a distance.

    PT_HD Vec3 at(float t) const { return origin + direction * t; }
};

// What we need to know about the point where a ray meets a surface.
struct Hit {
    float t = 0.0f;
    Vec3 point;
    Vec3 normal;              // Unit length, always on the side the ray came from.
    bool front_face = false;  // True if the ray arrived from outside the object.
    int material = -1;        // Index into the scene's material list.
};

// Fills in a Hit from the surface's outward normal. Flipping the normal toward
// the ray here means materials never have to ask which side they are on; glass,
// the one material that cares, reads front_face.
PT_HD inline Hit make_hit(const Ray& ray, float t, Vec3 outward_normal, int material) {
    Hit hit;
    hit.t = t;
    hit.point = ray.at(t);
    hit.front_face = dot(ray.direction, outward_normal) < 0.0f;
    hit.normal = hit.front_face ? outward_normal : -outward_normal;
    hit.material = material;
    return hit;
}
