#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>

#include "io/image.h"
#include "render/cpu_renderer.h"
#include "scene/scene_loader.h"
#ifdef PT_HAS_CUDA
#include "gpu/megakernel.h"
#endif

namespace {

const char* const kUsage =
    "usage: pt --scene <file> [--spp N] [--mode cpu|megakernel|wavefront]\n"
    "          [--bvh none|cpu_sah|lbvh] [--shadow-rays on|off] [--seed N]\n"
    "          [--out img.png]\n";

struct Options {
    std::string scene;
    std::string mode = "cpu";
    std::string bvh = "none";
    std::string out = "img.png";
    RenderSettings render;
};

int parse_int(const std::string& flag, const std::string& text, int minimum) {
    std::size_t used = 0;
    int value = 0;
    try {
        value = std::stoi(text, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used == 0 || used != text.size() || value < minimum) {
        throw std::runtime_error(flag + " needs a whole number of at least " +
                                 std::to_string(minimum) + ", got '" + text + "'");
    }
    return value;
}

bool parse_on_off(const std::string& flag, const std::string& text) {
    if (text == "on") return true;
    if (text == "off") return false;
    throw std::runtime_error(flag + " needs 'on' or 'off', got '" + text + "'");
}

Options parse_options(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; i += 2) {
        const std::string flag = argv[i];
        if (i + 1 >= argc) throw std::runtime_error("no value given for '" + flag + "'");
        const std::string value = argv[i + 1];
        if (flag == "--scene") options.scene = value;
        else if (flag == "--mode") options.mode = value;
        else if (flag == "--bvh") options.bvh = value;
        else if (flag == "--out") options.out = value;
        else if (flag == "--spp") options.render.samples_per_pixel = parse_int(flag, value, 1);
        else if (flag == "--seed") options.render.seed = parse_int(flag, value, 0);
        else if (flag == "--shadow-rays") options.render.shadow_rays = parse_on_off(flag, value);
        else throw std::runtime_error("unknown option '" + flag + "'");
    }
    if (options.scene.empty()) throw std::runtime_error("--scene is required");
    return options;
}

void check_supported(const Options& options) {
    if (options.mode == "wavefront") throw std::runtime_error("wavefront arrives in milestone 5");
    if (options.mode != "cpu" && options.mode != "megakernel") {
        throw std::runtime_error("unknown mode '" + options.mode + "'");
    }
    if (options.bvh == "cpu_sah") throw std::runtime_error("cpu_sah arrives in milestone 3");
    if (options.bvh == "lbvh") throw std::runtime_error("lbvh arrives in milestone 4");
    if (options.bvh != "none") throw std::runtime_error("unknown bvh '" + options.bvh + "'");
}

RenderResult render(const Scene& scene, const Options& options) {
    if (options.mode == "cpu") return render_cpu(scene, options.render);
#ifdef PT_HAS_CUDA
    if (!gpu_available()) throw std::runtime_error("no NVIDIA GPU found");
    std::printf("gpu:     %s\n", gpu_name().c_str());
    return render_megakernel(scene, options.render);
#else
    throw std::runtime_error("this build has no GPU support, because CUDA was not found");
#endif
}

void run(const Options& options) {
    const Scene scene = load_scene(options.scene);
    std::printf("scene:   %zu spheres, %zu triangles, %dx%d\n", scene.spheres.size(),
                scene.triangles.size(), scene.width, scene.height);

    const RenderResult result = render(scene, options);
    const int samples = options.render.samples_per_pixel;
    const double paths = static_cast<double>(scene.width) * scene.height * samples;
    std::printf("render:  %.1f ms at %d spp\n", result.milliseconds, samples);
    std::printf("rays:    %.1f million (%.2f per path)\n", result.ray_count / 1e6,
                result.ray_count / paths);
    // rays per ms / 1000 = millions of rays per second
    std::printf("speed:   %.2f Mrays/s\n", result.ray_count / result.milliseconds / 1000.0);

    write_png(result.image, options.out);
    std::printf("wrote:   %s\n", options.out.c_str());
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const Options options = parse_options(argc, argv);
        check_supported(options);
        run(options);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "error: %s\n%s", error.what(), kUsage);
        return 1;
    }
    return 0;
}
