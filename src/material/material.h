#pragma once

#include <cmath>

#include "geometry/ray.h"
#include "math/sampling.h"

enum class MaterialType { Lambertian, Metal, Dielectric, Emissive };

// One struct holds the parameters of every material type, and `type` says which
// ones apply. This wastes a few bytes but, unlike a class hierarchy, an array of
// these can be copied to the GPU as raw bytes.
struct Material {
    MaterialType type = MaterialType::Lambertian;
    Vec3 color;         // Lambertian, Metal: fraction of each color reflected.
                        // Emissive: brightness, which may be above 1.
    float fuzz = 0.0f;  // Metal: 0 is a perfect mirror, 1 is very rough.
    float ior = 1.0f;   // Dielectric: index of refraction, about 1.5 for glass.
};

// The outcome of light meeting a surface.
struct Scatter {
    Vec3 direction;  // Where the path goes next. Unit length.
    Vec3 color;      // What the path's throughput gets multiplied by.
};

// Mirror direction: keep the part along the surface, flip the part along the normal.
PT_HD inline Vec3 reflect(Vec3 incoming, Vec3 normal) {
    return incoming - normal * (2.0f * dot(incoming, normal));
}

// Snell's law. `eta` is (index on the incoming side) / (index on the far side).
// Returns false on total internal reflection, when no refracted ray exists.
PT_HD inline bool refract(Vec3 incoming, Vec3 normal, float eta, Vec3* refracted) {
    const float cos_in = -dot(incoming, normal);
    const float sin2_out = eta * eta * (1.0f - cos_in * cos_in);
    if (sin2_out >= 1.0f) return false;
    const float cos_out = std::sqrt(1.0f - sin2_out);
    *refracted = normalize(incoming * eta + normal * (eta * cos_in - cos_out));
    return true;
}

// Schlick's approximation of the Fresnel equations: the fraction of light that
// glass reflects. About 4% head-on, rising to 100% at grazing angles.
// `cosine` must be measured on the air side, where the angle is larger.
PT_HD inline float schlick_reflectance(float cosine, float ior) {
    const float r0 = (1.0f - ior) / (1.0f + ior);
    const float r0_squared = r0 * r0;
    const float m = 1.0f - cosine;
    return r0_squared + (1.0f - r0_squared) * m * m * m * m * m;
}

// Matte surface. In full, the weight of a sampled direction is
//     brdf * cos(theta) / pdf = (color / pi) * cos(theta) / (cos(theta) / pi) = color.
// Sampling with a cosine density makes everything but the color cancel.
template <typename Rng>
PT_HD bool scatter_lambertian(const Material& material, const Hit& hit, Rng& rng,
                              Scatter* scatter) {
    scatter->direction = sample_cosine_hemisphere(hit.normal, rng);
    scatter->color = material.color;
    return true;
}

template <typename Rng>
PT_HD bool scatter_metal(const Material& material, Vec3 incoming, const Hit& hit, Rng& rng,
                         Scatter* scatter) {
    const Vec3 offset = sample_unit_sphere_surface(rng) * material.fuzz;
    scatter->direction = normalize(reflect(incoming, hit.normal) + offset);
    scatter->color = material.color;
    // Fuzz can push the direction into the surface. Treat that light as absorbed.
    return dot(scatter->direction, hit.normal) > 0.0f;
}

// Real glass splits light into a reflected and a refracted ray. Following both
// would double the number of rays at every bounce, so we follow one at random,
// with the matching probability. On average the result is the same.
template <typename Rng>
PT_HD bool scatter_dielectric(const Material& material, Vec3 incoming, const Hit& hit, Rng& rng,
                              Scatter* scatter) {
    const float eta = hit.front_face ? 1.0f / material.ior : material.ior;
    scatter->color = {1.0f, 1.0f, 1.0f};  // Clear glass absorbs nothing.

    Vec3 refracted;
    const bool can_refract = refract(incoming, hit.normal, eta, &refracted);
    if (can_refract) {
        const float cos_in = -dot(incoming, hit.normal);
        const float cos_out = -dot(refracted, hit.normal);
        const float cos_air = hit.front_face ? cos_in : cos_out;
        if (rng.next_float() >= schlick_reflectance(cos_air, material.ior)) {
            scatter->direction = refracted;
            return true;
        }
    }
    scatter->direction = normalize(reflect(incoming, hit.normal));
    return true;
}

// Picks the path's next direction. Returns false if the light was absorbed.
template <typename Rng>
PT_HD bool scatter_ray(const Material& material, Vec3 incoming, const Hit& hit, Rng& rng,
                       Scatter* scatter) {
    switch (material.type) {
        case MaterialType::Lambertian: return scatter_lambertian(material, hit, rng, scatter);
        case MaterialType::Metal: return scatter_metal(material, incoming, hit, rng, scatter);
        case MaterialType::Dielectric:
            return scatter_dielectric(material, incoming, hit, rng, scatter);
        case MaterialType::Emissive: return false;  // Lights emit; they do not reflect.
    }
    return false;
}
