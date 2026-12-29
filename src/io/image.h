#pragma once

#include <string>
#include <vector>

#include "math/vec3.h"

// Linear RGB: a value of 2 means twice as much light as 1, with no upper limit.
// Pixels are stored row by row, starting at the top left.
struct Image {
    int width = 0;
    int height = 0;
    std::vector<Vec3> pixels;
};

// Converts to 8-bit sRGB and writes a PNG. Throws std::runtime_error on failure.
void write_png(const Image& image, const std::string& path);
