#include "check.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"

namespace {

constexpr float kFar = 1000.0f;

// A right triangle in the z = 0 plane:
//
//   v2 (0,1)
//    | \.
//    |   \.
//   v0 --- v1 (1,0)
const Triangle kTriangle = {{0, 0, 0}, {1, 0, 0}, {0, 1, 0}, 7};

// Shoots a ray straight down (-z) from height 5 above the point (x, y).
bool hit_from_above(float x, float y, Hit* hit) {
    const Ray ray = {{x, y, 5}, {0, 0, -1}};
    return intersect_triangle(kTriangle, ray, 0.0f, kFar, hit);
}

void test_triangle_hits() {
    Hit hit;
    check(hit_from_above(0.25f, 0.25f, &hit), "triangle: ray through the middle hits");
    check_near(hit.t, 5.0f, 1e-5f, "triangle: hit distance");
    check_near(hit.point, {0.25f, 0.25f, 0}, 1e-5f, "triangle: hit point");
    check_near(hit.normal, {0, 0, 1}, 1e-5f, "triangle: normal faces the ray");
    check(hit.front_face, "triangle: seen from the front");
    check(hit.material == 7, "triangle: material index is passed on");

    check(hit_from_above(0.02f, 0.02f, &hit), "triangle: hits near corner v0");
    check(hit_from_above(0.95f, 0.02f, &hit), "triangle: hits near corner v1");
    check(hit_from_above(0.02f, 0.95f, &hit), "triangle: hits near corner v2");
}

void test_triangle_from_behind() {
    Hit hit;
    const Ray ray = {{0.25f, 0.25f, -5}, {0, 0, 1}};
    check(intersect_triangle(kTriangle, ray, 0.0f, kFar, &hit), "triangle: back side is visible");
    check_near(hit.normal, {0, 0, -1}, 1e-5f, "triangle: normal is flipped on the back side");
    check(!hit.front_face, "triangle: back side is reported as such");
}

void test_triangle_misses() {
    Hit hit;
    check(!hit_from_above(-0.1f, 0.5f, &hit), "triangle: misses at (-0.1, 0.5)");
    check(!hit_from_above(0.5f, -0.1f, &hit), "triangle: misses at (0.5, -0.1)");
    check(!hit_from_above(0.7f, 0.7f, &hit), "triangle: misses at (0.7, 0.7)");
    check(!hit_from_above(1.2f, 0.1f, &hit), "triangle: misses at (1.2, 0.1)");
    check(!hit_from_above(0.1f, 1.2f, &hit), "triangle: misses at (0.1, 1.2)");

    const Ray parallel = {{-1, 0.25f, 0}, {1, 0, 0}};
    check(!intersect_triangle(kTriangle, parallel, 0.0f, kFar, &hit),
          "triangle: ray parallel to the plane misses");
    const Ray away = {{0.25f, 0.25f, 5}, {0, 0, 1}};
    check(!intersect_triangle(kTriangle, away, 0.0f, kFar, &hit),
          "triangle: ray pointing away misses");
    const Ray down = {{0.25f, 0.25f, 5}, {0, 0, -1}};
    check(!intersect_triangle(kTriangle, down, 0.0f, 4.0f, &hit),
          "triangle: hit beyond t_max is ignored");
}

void test_sphere() {
    const Sphere sphere = {{0, 0, 0}, 2.0f, 3};
    Hit hit;

    const Ray from_outside = {{0, 0, 5}, {0, 0, -1}};
    check(intersect_sphere(sphere, from_outside, 0.0f, kFar, &hit), "sphere: hit from outside");
    check_near(hit.t, 3.0f, 1e-5f, "sphere: nearest of the two hits is returned");
    check_near(hit.normal, {0, 0, 1}, 1e-5f, "sphere: outside normal");
    check(hit.front_face, "sphere: outside is the front");

    const Ray from_inside = {{0, 0, 0}, {0, 0, -1}};
    check(intersect_sphere(sphere, from_inside, 0.0f, kFar, &hit), "sphere: hit from inside");
    check_near(hit.t, 2.0f, 1e-5f, "sphere: exit distance");
    check_near(hit.normal, {0, 0, 1}, 1e-5f, "sphere: inside normal faces the ray");
    check(!hit.front_face, "sphere: inside is the back");

    const Ray passing_by = {{3, 0, 5}, {0, 0, -1}};
    check(!intersect_sphere(sphere, passing_by, 0.0f, kFar, &hit), "sphere: ray passes by");
    const Ray away = {{0, 0, 5}, {0, 0, 1}};
    check(!intersect_sphere(sphere, away, 0.0f, kFar, &hit), "sphere: ray pointing away misses");
}

}  // namespace

int main() {
    test_triangle_hits();
    test_triangle_from_behind();
    test_triangle_misses();
    test_sphere();
    return report("test_intersection");
}
