#pragma once

#include <string>

#include "render/render_types.h"
#include "scene/scene.h"

// Renders on the GPU with one big kernel that follows a whole path per thread.
// Throws std::runtime_error if CUDA reports a problem.
RenderResult render_megakernel(const Scene& scene, const RenderSettings& settings);

bool gpu_available();
std::string gpu_name();
