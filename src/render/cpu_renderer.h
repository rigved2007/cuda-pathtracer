#pragma once

#include "render/render_types.h"
#include "scene/scene.h"

// Renders on all CPU cores, averaging many random paths per pixel.
// The same seed always gives the same image, whatever the number of threads.
RenderResult render_cpu(const Scene& scene, const RenderSettings& settings);
