#pragma once

#include <sstream>
#include <string>

#include "io/image.h"
#include "scene/scene_loader.h"

// Scenes and helpers shared by the CPU and the GPU renderer tests.

// A sphere cannot light itself, so every path that hits it bounces once and then
// reaches the glowing surroundings: the result is exactly albedo * brightness.
const char* const kGreyFurnace = R"(
    image 16 16
    camera 0 0 4  0 0 0  0 1 0  10
    material grey lambertian 0.5 0.25 0.75
    material sky  emissive 2 2 2
    sphere 0 0 0 10 sky
    sphere 0 0 0 1  grey
)";

// Nothing here absorbs light and all light comes from surroundings of brightness
// 1. Every pixel must then average 1 however often a path bounces, so the objects
// become invisible. Light lost or gained in the loop, for instance by Russian
// roulette, shows up as a different average.
const char* const kWhiteFurnace = R"(
    image 32 32
    camera 0 0 4  0 0 0  0 1 0  25
    material white  lambertian 1 1 1
    material mirror metal 1 1 1  0
    material glass  dielectric 1.5
    material sky    emissive 1 1 1
    sphere 0 0 0 20 sky
    quad -1 -1 -1   2 0 0   0 0 2   white
    quad -1  1 -1   2 0 0   0 0 2   white
    quad -1 -1 -1   2 0 0   0 2 0   white
    quad -1 -1 -1   0 0 2   0 2 0   white
    quad  1 -1 -1   0 0 2   0 2 0   white
    sphere -0.5 -0.5 0 0.4 mirror
    sphere  0.5 -0.5 0 0.4 glass
)";

// Every material, and two lamps that differ in shape, color and size. The square one
// lights the objects on both of its sides, and the glass ball blocks shadow rays.
const char* const kTwoLamps = R"(
    image 32 32
    camera 0 0 4  0 0 0  0 1 0  40
    material grey  lambertian 0.7 0.7 0.7
    material glass dielectric 1.5
    material red   emissive 6 1 1
    material blue  emissive 1 2 9
    quad -1 -1 -1   2 0 0   0 0 2   grey
    quad -1  1 -1   2 0 0   0 0 2   grey
    quad -1 -1 -1   2 0 0   0 2 0   grey
    quad -0.5 0.2 -0.5   0.8 0 0   0 0 0.8   red
    sphere  0.6 -0.2 0 0.25 blue
    sphere -0.4 -0.6 0 0.35 glass
)";

inline Scene scene_from_text(const std::string& text) {
    std::istringstream stream(text);
    return parse_scene(stream);
}

inline Vec3 average_color(const Image& image) {
    Vec3 sum;
    for (const Vec3& pixel : image.pixels) sum = sum + pixel;
    return sum / static_cast<float>(image.pixels.size());
}
