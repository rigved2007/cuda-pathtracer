// Whole-renderer tests, using scenes whose correct image is known exactly.

#include <sstream>
#include <stdexcept>

#include "check.h"
#include "render/cpu_renderer.h"
#include "scene/scene_loader.h"

namespace {

Scene scene_from_text(const std::string& text) {
    std::istringstream stream(text);
    return parse_scene(stream);
}

Vec3 average_color(const Image& image) {
    Vec3 sum;
    for (const Vec3& pixel : image.pixels) sum = sum + pixel;
    return sum / static_cast<float>(image.pixels.size());
}

// A sphere cannot light itself, so every path that hits it bounces once and then
// reaches the glowing surroundings: the result is exactly albedo * brightness.
void test_grey_furnace() {
    const Scene scene = scene_from_text(R"(
        image 16 16
        camera 0 0 4  0 0 0  0 1 0  10
        material grey lambertian 0.5 0.25 0.75
        material sky  emissive 2 2 2
        sphere 0 0 0 10 sky
        sphere 0 0 0 1  grey
    )");
    const RenderResult result = render_cpu(scene, 64, 1);
    check_near(average_color(result.image), {1.0f, 0.5f, 1.5f}, 1e-3f,
               "grey furnace: pixel = albedo * brightness");
}

// Nothing here absorbs light and all light comes from surroundings of brightness
// 1. Every pixel must then average 1 however often a path bounces, so the objects
// become invisible. Light lost or gained in the loop, for instance by Russian
// roulette, shows up as a different average.
void test_white_furnace() {
    const Scene scene = scene_from_text(R"(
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
    )");
    const RenderResult result = render_cpu(scene, 1024, 1);
    check_near(average_color(result.image), {1, 1, 1}, 0.005f, "white furnace: average is 1");
}

void test_same_seed_same_image() {
    const Scene scene = scene_from_text(R"(
        image 24 24
        camera 0 0 4  0 0 0  0 1 0  40
        material grey lambertian 0.5 0.5 0.5
        material sky  emissive 1 1 1
        sphere 0 0 0 10 sky
        sphere 0 0 0 1 grey
        sphere 1 1 0 1 grey
    )");
    const RenderResult first = render_cpu(scene, 8, 42);
    const RenderResult second = render_cpu(scene, 8, 42);
    const RenderResult other_seed = render_cpu(scene, 8, 43);

    float same_seed_difference = 0.0f;
    float other_seed_difference = 0.0f;
    for (std::size_t i = 0; i < first.image.pixels.size(); ++i) {
        const Vec3 pixel = first.image.pixels[i];
        same_seed_difference += length(pixel - second.image.pixels[i]);
        other_seed_difference += length(pixel - other_seed.image.pixels[i]);
    }
    check(same_seed_difference == 0.0f, "determinism: same seed gives the same image");
    check(other_seed_difference > 0.0f, "determinism: another seed gives other noise");
    check(first.ray_count == second.ray_count, "determinism: same number of rays");
}

void test_bad_scene_is_rejected() {
    bool rejected = false;
    try {
        scene_from_text("sphere 0 0 0 1 no_such_material");
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check(rejected, "loader: undefined material is an error");
}

}  // namespace

int main() {
    test_grey_furnace();
    test_white_furnace();
    test_same_seed_same_image();
    test_bad_scene_is_rejected();
    return report("test_renderer");
}
