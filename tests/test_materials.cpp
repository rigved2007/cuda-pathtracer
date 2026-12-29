#include "check.h"
#include "material/material.h"
#include "math/rng.h"

namespace {

const Vec3 kUp = {0, 1, 0};

// A direction heading down onto a floor, `degrees` away from straight down.
Vec3 incoming_at(float degrees) {
    const float angle = degrees * kPi / 180.0f;
    return {std::sin(angle), -std::cos(angle), 0};
}

void test_reflect() {
    check_near(reflect({0.6f, -0.8f, 0}, kUp), {0.6f, 0.8f, 0}, 1e-6f, "reflect: mirror direction");
}

void test_refract() {
    Vec3 refracted;
    check(refract(incoming_at(0), kUp, 1.0f / 1.5f, &refracted), "refract: head-on enters glass");
    check_near(refracted, {0, -1, 0}, 1e-6f, "refract: head-on ray is not bent");

    // Snell's law: sin(30 degrees) / 1.5 = 1/3.
    check(refract(incoming_at(30), kUp, 1.0f / 1.5f, &refracted), "refract: 30 degrees enters");
    check_near(refracted.x, 1.0f / 3.0f, 1e-5f, "refract: Snell's law going into glass");

    // Leaving glass, the critical angle is asin(1 / 1.5) = 41.8 degrees.
    check(refract(incoming_at(41), kUp, 1.5f, &refracted), "refract: 41 degrees can leave glass");
    check(!refract(incoming_at(43), kUp, 1.5f, &refracted),
          "refract: total internal reflection at 43 degrees");
}

void test_schlick() {
    check_near(schlick_reflectance(1.0f, 1.5f), 0.04f, 1e-5f, "schlick: 4% head-on");
    check_near(schlick_reflectance(0.0f, 1.5f), 1.0f, 1e-5f, "schlick: 100% at grazing angle");
}

void test_cosine_sampling() {
    Pcg32 rng(1);
    const int count = 200000;
    float cosine_sum = 0.0f;
    bool all_above_surface = true;
    for (int i = 0; i < count; ++i) {
        const float cosine = dot(sample_cosine_hemisphere(kUp, rng), kUp);
        cosine_sum += cosine;
        all_above_surface = all_above_surface && cosine > -1e-4f;
    }
    check(all_above_surface, "cosine sampling: never points into the surface");
    // The mean of cos(theta) under the density cos(theta)/pi is 2/3. A uniform
    // hemisphere would give 1/2.
    check_near(cosine_sum / count, 2.0f / 3.0f, 0.003f, "cosine sampling: average cosine");
}

}  // namespace

int main() {
    test_reflect();
    test_refract();
    test_schlick();
    test_cosine_sampling();
    return report("test_materials");
}
