#pragma once

#include <curand_kernel.h>

#include <cstdint>

#include "render/trace_path.h"

// The GPU counterpart of Pcg32: random numbers from curand's Philox generator.
//
// Philox computes its n-th number directly from (seed, stream, n) instead of
// stepping through all earlier ones. Every thread can therefore jump straight to
// its own numbers, and no generator state has to be kept between launches.
class GpuRng {
public:
    __device__ GpuRng(uint64_t seed, int pixel, int sample) {
        // Each pixel gets its own stream, and each sample its own section of it.
        const unsigned long long offset = static_cast<unsigned long long>(sample) * kNumbersPerPath;
        curand_init(seed, pixel, offset, &state_);
    }

    // Uniform in [0, 1), like Pcg32. curand_uniform() returns values in (0, 1]
    // instead, and a 1 would break code such as "pick lamp number random * count".
    __device__ float next_float() {
        return static_cast<float>(curand(&state_) >> 8) * (1.0f / 16777216.0f);
    }

private:
    // Room for the longest possible path, so that sections never overlap: 2 numbers
    // for the camera ray and at most 6 per bounce (3 to pick a point on a lamp, 2 for
    // the new direction, 1 for roulette).
    static constexpr unsigned long long kNumbersPerPath = 4096;
    static_assert(2 + 6 * kMaxBounces <= kNumbersPerPath, "paths would share random numbers");

    curandStatePhilox4_32_10_t state_;
};
