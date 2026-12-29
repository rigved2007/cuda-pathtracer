#include "io/image.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace {

// Screens expect values encoded with the sRGB curve, which spends more of the
// 256 available steps on dark tones, where our eyes notice differences most.
uint8_t to_srgb_byte(float linear) {
    const float clamped = std::clamp(linear, 0.0f, 1.0f);
    const float encoded = clamped <= 0.0031308f
                              ? 12.92f * clamped
                              : 1.055f * std::pow(clamped, 1.0f / 2.4f) - 0.055f;
    return static_cast<uint8_t>(encoded * 255.0f + 0.5f);
}

}  // namespace

void write_png(const Image& image, const std::string& path) {
    std::vector<uint8_t> bytes;
    bytes.reserve(image.pixels.size() * 3);
    for (const Vec3& pixel : image.pixels) {
        bytes.push_back(to_srgb_byte(pixel.x));
        bytes.push_back(to_srgb_byte(pixel.y));
        bytes.push_back(to_srgb_byte(pixel.z));
    }
    const int bytes_per_row = image.width * 3;
    if (!stbi_write_png(path.c_str(), image.width, image.height, 3, bytes.data(), bytes_per_row)) {
        throw std::runtime_error("cannot write image '" + path + "'");
    }
}
