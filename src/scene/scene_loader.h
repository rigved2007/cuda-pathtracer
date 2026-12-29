#pragma once

#include <istream>
#include <string>

#include "scene/scene.h"

// Reads the text scene format described in docs/DESIGN.md.
// Both throw std::runtime_error, naming the line, if the text is not valid.
Scene load_scene(const std::string& path);
Scene parse_scene(std::istream& input);
