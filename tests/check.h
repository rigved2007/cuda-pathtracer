#pragma once

#include <cmath>
#include <cstdio>

#include "math/vec3.h"

// A tiny test helper: prints each failure, and main() returns the failure count
// so that CTest sees a non-zero exit code.
inline int g_failures = 0;

inline void check(bool passed, const char* description) {
    if (passed) return;
    ++g_failures;
    std::printf("FAILED: %s\n", description);
}

inline void check_near(float actual, float expected, float tolerance, const char* description) {
    if (std::fabs(actual - expected) <= tolerance) return;  // Also fails on NaN.
    ++g_failures;
    std::printf("FAILED: %s: got %g, expected %g (+/- %g)\n", description, actual, expected,
                tolerance);
}

inline void check_near(Vec3 actual, Vec3 expected, float tolerance, const char* description) {
    if (length(actual - expected) <= tolerance) return;
    ++g_failures;
    std::printf("FAILED: %s: got (%g, %g, %g), expected (%g, %g, %g)\n", description, actual.x,
                actual.y, actual.z, expected.x, expected.y, expected.z);
}

inline int report(const char* name) {
    std::printf("%s: %s\n", name, g_failures == 0 ? "all passed" : "FAILED");
    return g_failures == 0 ? 0 : 1;
}
