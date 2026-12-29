#pragma once

#include <cstdint>

#include "io/image.h"
#include "scene/scene.h"

struct RenderResult {
    Image image;
    uint64_t ray_count = 0;
    double milliseconds = 0.0;
};

// Renders on all CPU cores, averaging `samples_per_pixel` random paths per pixel.
// The same seed always gives the same image, whatever the number of threads.
RenderResult render_cpu(const Scene& scene, int samples_per_pixel, uint64_t seed);
