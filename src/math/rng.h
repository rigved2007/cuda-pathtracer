#pragma once

#include <cstdint>

// PCG32 random number generator (O'Neill 2014, https://www.pcg-random.org).
// Chosen because it is tiny (8 bytes of state) and has no visible patterns.
//
// CPU only: the GPU version will use curand. Shared code therefore takes "some
// Rng with a next_float()" as a template parameter instead of naming this class.
class Pcg32 {
public:
    explicit Pcg32(uint64_t seed) {
        state_ = seed + kIncrement;
        next_u32();
    }

    // Uniform in [0, 1). Only 24 bits are used because that is all a float can
    // hold; using 32 could round up to exactly 1.0.
    float next_float() { return static_cast<float>(next_u32() >> 8) * (1.0f / 16777216.0f); }

private:
    static constexpr uint64_t kMultiplier = 6364136223846793005ULL;
    static constexpr uint64_t kIncrement = 1442695040888963407ULL;

    uint32_t next_u32() {
        const uint64_t old = state_;
        state_ = old * kMultiplier + kIncrement;
        const uint32_t xorshifted = static_cast<uint32_t>(((old >> 18u) ^ old) >> 27u);
        const uint32_t rotation = static_cast<uint32_t>(old >> 59u);
        return (xorshifted >> rotation) | (xorshifted << ((32u - rotation) & 31u));
    }

    uint64_t state_;
};

// Scrambles the bits of x (the SplitMix64 finalizer), so that neighbouring
// inputs give unrelated outputs.
inline uint64_t hash_u64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

// Every (pixel, sample) pair gets its own generator. The image then does not
// depend on which thread renders which pixel, or in what order.
inline Pcg32 make_sample_rng(uint64_t seed, uint32_t pixel, uint32_t sample) {
    const uint64_t path_id = (static_cast<uint64_t>(pixel) << 32) | sample;
    return Pcg32(hash_u64(hash_u64(seed) ^ path_id));
}
