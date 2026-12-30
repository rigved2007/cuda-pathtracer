#pragma once

#include <cstdint>

#include "io/image.h"

// What every renderer takes and returns, so that they can be swapped and compared.
struct RenderSettings {
    int samples_per_pixel = 64;
    uint64_t seed = 0;
    bool shadow_rays = true;
};

struct RenderResult {
    Image image;
    uint64_t ray_count = 0;
    double milliseconds = 0.0;  // Tracing only: no scene upload or image download.
};
