#pragma once

#include "gpu/device_buffer.h"
#include "scene/scene.h"

// A copy of the scene's lists in GPU memory.
class GpuScene {
public:
    explicit GpuScene(const Scene& scene)
        : spheres_(scene.spheres),
          triangles_(scene.triangles),
          materials_(scene.materials),
          lamps_(scene.lamps),
          view_(scene.view()) {
        // The counts are the same as on the CPU. Only the addresses differ.
        view_.spheres = spheres_.data();
        view_.triangles = triangles_.data();
        view_.materials = materials_.data();
        view_.lamps = lamps_.data();
    }

    SceneView view() const { return view_; }

private:
    DeviceBuffer<Sphere> spheres_;
    DeviceBuffer<Triangle> triangles_;
    DeviceBuffer<Material> materials_;
    DeviceBuffer<Lamp> lamps_;
    SceneView view_;
};
