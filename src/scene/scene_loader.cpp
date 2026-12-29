#include "scene/scene_loader.h"

#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace {

struct CameraSettings {
    Vec3 from;
    Vec3 at;
    Vec3 up;
    float vertical_fov = 0.0f;
};

class SceneParser {
public:
    Scene parse(std::istream& input) {
        std::string line;
        int line_number = 0;
        while (std::getline(input, line)) {
            ++line_number;
            try {
                parse_line(line);
            } catch (const std::runtime_error& error) {
                throw std::runtime_error("scene line " + std::to_string(line_number) + ": " +
                                         error.what());
            }
        }
        return finish();
    }

private:
    void parse_line(const std::string& line) {
        std::istringstream words(line.substr(0, line.find('#')));  // '#' starts a comment.
        std::string keyword;
        if (!(words >> keyword)) return;

        if (keyword == "image") parse_image(words);
        else if (keyword == "camera") parse_camera(words);
        else if (keyword == "material") parse_material(words);
        else if (keyword == "sphere") parse_sphere(words);
        else if (keyword == "triangle") parse_triangle(words);
        else if (keyword == "quad") parse_quad(words);
        else throw std::runtime_error("unknown keyword '" + keyword + "'");

        std::string extra;
        if (words >> extra) throw std::runtime_error("unexpected extra text '" + extra + "'");
    }

    template <typename T>
    static T read(std::istringstream& words) {
        T value;
        if (!(words >> value)) throw std::runtime_error("missing or malformed value");
        return value;
    }

    static Vec3 read_vec3(std::istringstream& words) {
        Vec3 value;
        value.x = read<float>(words);
        value.y = read<float>(words);
        value.z = read<float>(words);
        return value;
    }

    int read_material_name(std::istringstream& words) const {
        const std::string name = read<std::string>(words);
        const auto found = material_index_.find(name);
        if (found == material_index_.end()) {
            throw std::runtime_error("material '" + name + "' has not been defined");
        }
        return found->second;
    }

    void parse_image(std::istringstream& words) {
        scene_.width = read<int>(words);
        scene_.height = read<int>(words);
        if (scene_.width <= 0 || scene_.height <= 0) {
            throw std::runtime_error("image size must be positive");
        }
    }

    void parse_camera(std::istringstream& words) {
        camera_.from = read_vec3(words);
        camera_.at = read_vec3(words);
        camera_.up = read_vec3(words);
        camera_.vertical_fov = read<float>(words);
        if (camera_.vertical_fov <= 0.0f || camera_.vertical_fov >= 180.0f) {
            throw std::runtime_error("field of view must be between 0 and 180 degrees");
        }
    }

    void parse_material(std::istringstream& words) {
        const std::string name = read<std::string>(words);
        const std::string type = read<std::string>(words);
        Material material;
        if (type == "lambertian") {
            material.type = MaterialType::Lambertian;
            material.color = read_vec3(words);
        } else if (type == "metal") {
            material.type = MaterialType::Metal;
            material.color = read_vec3(words);
            material.fuzz = read<float>(words);
        } else if (type == "dielectric") {
            material.type = MaterialType::Dielectric;
            material.ior = read<float>(words);
        } else if (type == "emissive") {
            material.type = MaterialType::Emissive;
            material.color = read_vec3(words);
        } else {
            throw std::runtime_error("unknown material type '" + type + "'");
        }
        material_index_[name] = static_cast<int>(scene_.materials.size());
        scene_.materials.push_back(material);
    }

    void parse_sphere(std::istringstream& words) {
        Sphere sphere;
        sphere.center = read_vec3(words);
        sphere.radius = read<float>(words);
        sphere.material = read_material_name(words);
        scene_.spheres.push_back(sphere);
    }

    void parse_triangle(std::istringstream& words) {
        Triangle triangle;
        triangle.v0 = read_vec3(words);
        triangle.v1 = read_vec3(words);
        triangle.v2 = read_vec3(words);
        triangle.material = read_material_name(words);
        scene_.triangles.push_back(triangle);
    }

    // A quad is stored as two triangles, so the renderer has one shape fewer to handle.
    void parse_quad(std::istringstream& words) {
        const Vec3 corner = read_vec3(words);
        const Vec3 side_a = read_vec3(words);
        const Vec3 side_b = read_vec3(words);
        const int material = read_material_name(words);
        const Vec3 opposite = corner + side_a + side_b;
        scene_.triangles.push_back({corner, corner + side_a, opposite, material});
        scene_.triangles.push_back({corner, opposite, corner + side_b, material});
    }

    void collect_lamps() {
        for (std::size_t i = 0; i < scene_.spheres.size(); ++i) {
            if (is_emissive(scene_.spheres[i].material)) {
                scene_.lamps.push_back({true, static_cast<int>(i)});
            }
        }
        for (std::size_t i = 0; i < scene_.triangles.size(); ++i) {
            if (is_emissive(scene_.triangles[i].material)) {
                scene_.lamps.push_back({false, static_cast<int>(i)});
            }
        }
    }

    bool is_emissive(int material) const {
        return scene_.materials[material].type == MaterialType::Emissive;
    }

    // The camera needs the image's aspect ratio, and the file may give the two in
    // either order, so the camera is built once everything has been read.
    Scene finish() {
        if (scene_.width == 0) throw std::runtime_error("scene has no 'image' line");
        if (camera_.vertical_fov == 0.0f) throw std::runtime_error("scene has no 'camera' line");
        const float aspect = static_cast<float>(scene_.width) / static_cast<float>(scene_.height);
        scene_.camera =
            make_camera(camera_.from, camera_.at, camera_.up, camera_.vertical_fov, aspect);
        collect_lamps();
        return scene_;
    }

    Scene scene_;
    CameraSettings camera_;
    std::map<std::string, int> material_index_;
};

}  // namespace

Scene parse_scene(std::istream& input) { return SceneParser().parse(input); }

Scene load_scene(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("cannot open scene file '" + path + "'");
    return parse_scene(file);
}
