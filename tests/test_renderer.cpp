// Whole-renderer tests, using scenes whose correct image is known exactly.

#include <stdexcept>

#include "check.h"
#include "render/cpu_renderer.h"
#include "test_scenes.h"

namespace {

RenderResult render(const Scene& scene, int samples_per_pixel, uint64_t seed, bool shadow_rays) {
    RenderSettings settings;
    settings.samples_per_pixel = samples_per_pixel;
    settings.seed = seed;
    settings.shadow_rays = shadow_rays;
    return render_cpu(scene, settings);
}

void test_grey_furnace() {
    const Scene scene = scene_from_text(kGreyFurnace);
    const Vec3 expected = {1.0f, 0.5f, 1.5f};
    check_near(average_color(render(scene, 64, 1, false).image), expected, 1e-3f,
               "grey furnace, shadow rays off: pixel = albedo * brightness");
    check_near(average_color(render(scene, 1024, 1, true).image), expected, 0.02f,
               "grey furnace, shadow rays on: pixel = albedo * brightness");
}

void test_white_furnace() {
    const Scene scene = scene_from_text(kWhiteFurnace);
    check_near(average_color(render(scene, 1024, 1, false).image), {1, 1, 1}, 0.005f,
               "white furnace, shadow rays off: average is 1");
    check_near(average_color(render(scene, 1024, 1, true).image), {1, 1, 1}, 0.02f,
               "white furnace, shadow rays on: average is 1");
}

// Finding lamps by chance and aiming at them are two ways to compute the same
// image.
void test_shadow_rays_do_not_change_the_average() {
    const Scene scene = scene_from_text(kTwoLamps);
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
