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

RenderResult render(const Scene& scene, int samples_per_pixel, uint64_t seed, bool shadow_rays) {
    RenderSettings settings;
    settings.samples_per_pixel = samples_per_pixel;
    settings.seed = seed;
    settings.shadow_rays = shadow_rays;
    return render_cpu(scene, settings);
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
    const Vec3 expected = {1.0f, 0.5f, 1.5f};
    check_near(average_color(render(scene, 64, 1, false).image), expected, 1e-3f,
               "grey furnace, shadow rays off: pixel = albedo * brightness");
    check_near(average_color(render(scene, 1024, 1, true).image), expected, 0.02f,
               "grey furnace, shadow rays on: pixel = albedo * brightness");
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
    check_near(average_color(render(scene, 1024, 1, false).image), {1, 1, 1}, 0.005f,
               "white furnace, shadow rays off: average is 1");
    check_near(average_color(render(scene, 1024, 1, true).image), {1, 1, 1}, 0.02f,
               "white furnace, shadow rays on: average is 1");
}

// Finding lamps by chance and aiming at them are two ways to compute the same
// image. The lamps differ in shape, color and size, the square one lights the
// objects on both of its sides, and the glass ball blocks shadow rays.
void test_shadow_rays_do_not_change_the_average() {
    const Scene scene = scene_from_text(R"(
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
    )");
    const Vec3 by_chance = average_color(render(scene, 4096, 1, false).image);
    const Vec3 aimed = average_color(render(scene, 1024, 2, true).image);
    check_near(aimed, by_chance, 0.01f, "shadow rays on and off give the same average");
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
    const RenderResult first = render(scene, 8, 42, true);
    const RenderResult second = render(scene, 8, 42, true);
    const RenderResult other_seed = render(scene, 8, 43, true);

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
    test_shadow_rays_do_not_change_the_average();
    test_same_seed_same_image();
    test_bad_scene_is_rejected();
    return report("test_renderer");
}
