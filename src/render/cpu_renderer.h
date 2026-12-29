#pragma once

#include <cstdint>

#include "io/image.h"
#include "scene/scene.h"

struct RenderSettings {
    int samples_per_pixel = 64;
    uint64_t seed = 0;
    bool shadow_rays = true;
};

struct RenderResult {
    Image image;
    uint64_t ray_count = 0;
    double milliseconds = 0.0;
};

// Renders on all CPU cores, averaging many random paths per pixel.
// The same seed always gives the same image, whatever the number of threads.
RenderResult render_cpu(const Scene& scene, const RenderSettings& settings);
