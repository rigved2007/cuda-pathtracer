#pragma once

#include <vector>

#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "material/material.h"
#include "scene/camera.h"

// Names one glowing shape, so that shadow rays can pick a lamp directly instead of
// searching the whole scene for one.
struct Lamp {
    bool is_sphere = false;
    int index = 0;  // Into the sphere or the triangle list.
};

// What the rendering code sees: plain pointers and counts. std::vector does not
// work inside a CUDA kernel, but this struct does. On the GPU the pointers will
// simply point at GPU memory instead.
struct SceneView {
    const Sphere* spheres = nullptr;
    int sphere_count = 0;
    const Triangle* triangles = nullptr;
    int triangle_count = 0;
    const Material* materials = nullptr;
    const Lamp* lamps = nullptr;
    int lamp_count = 0;
};

// Owns the scene's memory on the CPU.
struct Scene {
    std::vector<Sphere> spheres;
    std::vector<Triangle> triangles;
    std::vector<Material> materials;
    std::vector<Lamp> lamps;
    Camera camera;
    int width = 0;
    int height = 0;

    SceneView view() const {
        return {spheres.data(), static_cast<int>(spheres.size()), triangles.data(),
                static_cast<int>(triangles.size()), materials.data(), lamps.data(),
                static_cast<int>(lamps.size())};
    }
};

// Finds the closest surface along the ray by testing every primitive: this is
// --bvh none. Lowering `closest` after each hit makes later, farther hits fail.
PT_HD inline bool intersect_scene(const SceneView& scene, const Ray& ray, float t_min, float t_max,
                                  Hit* hit) {
    float closest = t_max;
    bool found = false;
    for (int i = 0; i < scene.sphere_count; ++i) {
        if (intersect_sphere(scene.spheres[i], ray, t_min, closest, hit)) {
            closest = hit->t;
            found = true;
        }
    }
    for (int i = 0; i < scene.triangle_count; ++i) {
        if (intersect_triangle(scene.triangles[i], ray, t_min, closest, hit)) {
            closest = hit->t;
            found = true;
        }
    }
    return found;
}

// Is anything at all in the way? Unlike intersect_scene this can stop at the first
// hit, because a shadow ray does not care which object blocks it.
PT_HD inline bool is_blocked(const SceneView& scene, const Ray& ray, float t_min, float t_max) {
    Hit unused;
    for (int i = 0; i < scene.sphere_count; ++i) {
        if (intersect_sphere(scene.spheres[i], ray, t_min, t_max, &unused)) return true;
    }
    for (int i = 0; i < scene.triangle_count; ++i) {
        if (intersect_triangle(scene.triangles[i], ray, t_min, t_max, &unused)) return true;
    }
    return false;
}
