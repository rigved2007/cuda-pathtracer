#include "render/cpu_renderer.h"

#include <chrono>

#include "math/rng.h"
#include "render/trace_path.h"

namespace {

// Averages many random paths through one pixel (Monte Carlo integration).
PathResult render_pixel(const Scene& scene, const SceneView& view, int x, int y,
                        const RenderSettings& settings) {
    PathResult total;
    for (int sample = 0; sample < settings.samples_per_pixel; ++sample) {
        Pcg32 rng = make_sample_rng(settings.seed, static_cast<uint32_t>(y * scene.width + x),
                                    static_cast<uint32_t>(sample));
        // Aiming at a random spot inside the pixel, not its center, smooths edges.
        const float u = (x + rng.next_float()) / scene.width;
        const float v = 1.0f - (y + rng.next_float()) / scene.height;  // Row 0 is the top.
        const PathResult path =
            trace_path(view, scene.camera.make_ray(u, v), settings.shadow_rays, rng);
        total.color = total.color + path.color;
        total.ray_count += path.ray_count;
    }
    total.color = total.color / static_cast<float>(settings.samples_per_pixel);
    return total;
}

}  // namespace

RenderResult render_cpu(const Scene& scene, const RenderSettings& settings) {
    RenderResult result;
    result.image = {scene.width, scene.height, std::vector<Vec3>(scene.width * scene.height)};
    const SceneView view = scene.view();
    uint64_t ray_count = 0;

    const auto start = std::chrono::steady_clock::now();
    // Some rows take far longer than others (glass versus empty background), so
    // threads fetch one row at a time instead of getting a fixed share up front.
#pragma omp parallel for schedule(dynamic, 1) reduction(+ : ray_count)
    for (int y = 0; y < scene.height; ++y) {
        for (int x = 0; x < scene.width; ++x) {
            const PathResult pixel = render_pixel(scene, view, x, y, settings);
            result.image.pixels[y * scene.width + x] = pixel.color;
            ray_count += static_cast<uint64_t>(pixel.ray_count);
        }
    }
    const auto end = std::chrono::steady_clock::now();

    result.ray_count = ray_count;
    result.milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
    return result;
}
