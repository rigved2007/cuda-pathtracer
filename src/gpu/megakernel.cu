#include "gpu/megakernel.h"

#include <chrono>

#include "gpu/device_buffer.h"
#include "gpu/gpu_rng.h"
#include "gpu/gpu_scene.h"
#include "render/trace_path.h"

namespace {

// Threads are launched in square blocks. The GPU splits a block into warps of 32
// threads that run in step, so an 8x8 block becomes two warps of 8x4 pixels. Pixels
// that close together mostly hit the same things and so mostly run the same code.
constexpr int kBlockSize = 8;

// CORE: the code each GPU thread runs. A thread traces one path for one pixel and
// adds the result to that pixel's total. No other thread in the same launch touches
// that pixel, so the addition needs no locking.
__global__ void megakernel(SceneView scene, Camera camera, int width, int height, int sample,
                           uint64_t seed, bool shadow_rays, PathResult* pixels) {
    const int x = blockIdx.x * kBlockSize + threadIdx.x;
    const int y = blockIdx.y * kBlockSize + threadIdx.y;
    // Blocks at the right and bottom edges can stick out of the image.
    if (x >= width || y >= height) return;
    const int pixel = y * width + x;

    GpuRng rng(seed, pixel, sample);
    const Ray ray = make_pixel_ray(camera, width, height, x, y, rng);
    const PathResult path = trace_path(scene, ray, shadow_rays, rng);

    pixels[pixel].color = pixels[pixel].color + path.color;
    pixels[pixel].ray_count += path.ray_count;
}

// How many blocks are needed to cover `pixels` pixels.
int block_count(int pixels) { return (pixels + kBlockSize - 1) / kBlockSize; }

// One launch per sample rather than one launch that loops over all samples: Windows
// resets a GPU that spends more than about 2 seconds on a single launch.
void launch_all_samples(const Scene& scene, const SceneView& view, const RenderSettings& settings,
                        PathResult* pixels) {
    const dim3 blocks(block_count(scene.width), block_count(scene.height));
    const dim3 threads_per_block(kBlockSize, kBlockSize);
    for (int sample = 0; sample < settings.samples_per_pixel; ++sample) {
        megakernel<<<blocks, threads_per_block>>>(view, scene.camera, scene.width, scene.height,
                                                  sample, settings.seed, settings.shadow_rays,
                                                  pixels);
        check_cuda(cudaGetLastError(), "launch the megakernel");
    }
}

// Turns per-pixel totals into the final average image.
RenderResult make_result(const Scene& scene, const RenderSettings& settings,
                         const std::vector<PathResult>& totals) {
    RenderResult result;
    result.image = {scene.width, scene.height, {}};
    result.image.pixels.reserve(totals.size());
    for (const PathResult& total : totals) {
        result.image.pixels.push_back(total.color / static_cast<float>(settings.samples_per_pixel));
        result.ray_count += static_cast<uint64_t>(total.ray_count);
    }
    return result;
}

}  // namespace

RenderResult render_megakernel(const Scene& scene, const RenderSettings& settings) {
    const GpuScene gpu_scene(scene);
    const DeviceBuffer<PathResult> pixels(static_cast<std::size_t>(scene.width) * scene.height);
    check_cuda(cudaDeviceSynchronize(), "finish the upload");

    const auto start = std::chrono::steady_clock::now();
    launch_all_samples(scene, gpu_scene.view(), settings, pixels.data());
    // A launch only puts work in the GPU's queue. Without waiting here, the clock
    // would stop before the rendering is done.
    check_cuda(cudaDeviceSynchronize(), "render");
    const auto end = std::chrono::steady_clock::now();

    RenderResult result = make_result(scene, settings, pixels.download());
    result.milliseconds = std::chrono::duration<double, std::milli>(end - start).count();
    return result;
}

bool gpu_available() {
    int count = 0;
    return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
}

std::string gpu_name() {
    cudaDeviceProp properties;
    check_cuda(cudaGetDeviceProperties(&properties, 0), "identify the GPU");
    return properties.name;
}
