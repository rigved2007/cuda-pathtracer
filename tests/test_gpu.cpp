// Checks the GPU renderer against known results and against the CPU renderer.

#include <cstdio>

#include "check.h"
#include "gpu/megakernel.h"
#include "render/cpu_renderer.h"
#include "test_scenes.h"

namespace {

RenderSettings settings_with(int samples_per_pixel, uint64_t seed) {
    RenderSettings settings;
    settings.samples_per_pixel = samples_per_pixel;
    settings.seed = seed;
    return settings;
}

void test_furnaces() {
    const RenderSettings settings = settings_with(4096, 1);
    const Image grey = render_megakernel(scene_from_text(kGreyFurnace), settings).image;
    check_near(average_color(grey), {1.0f, 0.5f, 1.5f}, 0.01f, "gpu: grey furnace");
    const Image white = render_megakernel(scene_from_text(kWhiteFurnace), settings).image;
    check_near(average_color(white), {1, 1, 1}, 0.01f, "gpu: white furnace");
}

// The largest error alone would mostly measure noise, so this looks at the average
// error over all pixels. It prints where the largest one is, to help with debugging.
float mean_pixel_difference(const Image& a, const Image& b) {
    float sum = 0.0f;
    float largest = 0.0f;
    std::size_t largest_index = 0;
    for (std::size_t i = 0; i < a.pixels.size(); ++i) {
        const float difference = length(a.pixels[i] - b.pixels[i]);
        sum += difference;
        if (difference > largest) {
            largest = difference;
            largest_index = i;
        }
    }
    std::printf("  largest difference: %.3f at x=%zu, y=%zu of a %dx%d image\n", largest,
                largest_index % a.width, largest_index / a.width, a.width, a.height);
    return sum / static_cast<float>(a.pixels.size());
}

// The two use different random numbers, so their images differ by noise. Noise
// shrinks as the sample count grows and mistakes do not, so with many samples even a
// small limit is only exceeded by a mistake.
void test_matches_cpu(int width, int height) {
    Scene scene = scene_from_text(kTwoLamps);
    scene.width = width;
    scene.height = height;
    const Image cpu = render_cpu(scene, settings_with(4096, 1)).image;
    const Image gpu = render_megakernel(scene, settings_with(16384, 2)).image;
    std::printf("cpu against gpu at %dx%d\n", width, height);
    check_near(mean_pixel_difference(cpu, gpu), 0.0f, 0.02f, "gpu: pixels match the cpu");
    check_near(average_color(gpu), average_color(cpu), 0.005f, "gpu: average matches the cpu");
}

void test_same_seed_same_image() {
    const Scene scene = scene_from_text(kTwoLamps);
    const Image first = render_megakernel(scene, settings_with(8, 42)).image;
    const Image second = render_megakernel(scene, settings_with(8, 42)).image;
    const Image other = render_megakernel(scene, settings_with(8, 43)).image;
    float same_seed = 0.0f;
    float other_seed = 0.0f;
    for (std::size_t i = 0; i < first.pixels.size(); ++i) {
        same_seed += length(first.pixels[i] - second.pixels[i]);
        other_seed += length(first.pixels[i] - other.pixels[i]);
    }
    check(same_seed == 0.0f, "gpu: same seed gives the same image");
    check(other_seed > 0.0f, "gpu: another seed gives other noise");
}

}  // namespace

int main() {
    if (!gpu_available()) {
        std::printf("test_gpu: skipped, no NVIDIA GPU found\n");
        return 77;
    }
    test_furnaces();
    test_matches_cpu(32, 32);
    test_matches_cpu(45, 30);
    test_same_seed_same_image();
    return report("test_gpu");
}
