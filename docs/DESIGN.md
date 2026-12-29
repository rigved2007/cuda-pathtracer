# Design notes

One section per milestone: what the code does, why it is built that way, and what
was rejected. Read it next to the source.

## Milestone 1a: a CPU path tracer

### The question a path tracer answers

How much light arrives at each pixel? Light leaves a lamp, bounces around the
scene and sometimes enters the camera. Almost none of it does, so we follow paths
backwards: start at the camera and bounce until we find a lamp. Light travels the
same way in both directions, so the answer is the same.

The light leaving a surface point `x` toward direction `o` is given by the
rendering equation:

    L(x, o) = E(x, o) + integral over directions i of  f(x, i, o) * L(x, i) * cos(theta_i)

`E` is light the surface emits, `f` (the BRDF) says how the material redirects
light, and `cos(theta_i)` accounts for light at a shallow angle being spread over
more surface. `L` appears on both sides: incoming light at one point is outgoing
light from another. That is why paths bounce.

### Monte Carlo: averaging random guesses

The integral has no formula, so it is estimated: pick a random direction `i` with
probability density `pdf(i)`, evaluate `f * L * cos / pdf`, and average many such
samples. Dividing by the density corrects for picking some directions more often
than others.

The noise shrinks with the square root of the sample count: **4x the samples gives
half the noise**.

### Path state and the loop (`src/render/trace_path.h`)

Two variables survive from one bounce to the next:

| Variable     | Meaning                                                              |
|--------------|----------------------------------------------------------------------|
| `ray`        | Where the path is and where it is heading                            |
| `throughput` | Fraction of red, green and blue that survives the bounces so far     |

At a lamp, the path's result is `throughput * lamp brightness`. A path that
escapes the scene or is absorbed returns black.

Rejected: recursion, which mirrors the equation but needs stack memory for every
bounce of every path. A GPU runs many thousands of paths at once.

### Russian roulette

A path in a closed room might never find a lamp. Cutting all paths at a fixed
length would lose their light and make every image slightly too dark. Instead,
from bounce 3 on, a path survives with probability `p` (its largest throughput
component, clamped to 0.05-0.95) and survivors are divided by `p`:

    average = p * (x / p) + (1 - p) * 0 = x

The average is unchanged. Only the noise goes up a little, in exchange for not
spending time on paths that carry almost no light.

### Materials (`src/material/material.h`)

* **Lambertian** (matte): the BRDF is `color / pi`. Directions are sampled with
  density `cos(theta) / pi`, so `f * cos / pdf` simplifies to just `color`.
* **Metal**: the mirror direction plus a random offset scaled by `fuzz`. This is a
  simple stand-in for roughness, not a physical model.
* **Dielectric** (glass): Snell's law bends the ray and Schlick's approximation
  gives the reflected fraction. One of the two directions is chosen at random with
  that probability. Past the critical angle everything is reflected (total
  internal reflection).
* **Emissive** (lamps): end the path. Both sides of a lamp glow.

Known simplification: radiance should be scaled when it crosses into glass. The
factors cancel once the ray leaves again, so only a camera or lamp *inside* glass
would look wrong.

### Intersections (`src/geometry/`)

* **Sphere**: put the ray into the sphere equation and solve a quadratic.
* **Triangle** (Möller–Trumbore): write the hit point as
  `p = w*v0 + u*v1 + v*v2` with `w + u + v = 1`. The point is inside when none of
  the three weights is negative.

A bounced ray starts on a surface, and rounding could make it hit that same
surface again. Hits closer than `1e-4` are ignored. Scenes should therefore be
roughly 1 to 100 units in size. Rejected for now: nudging the start point along
the normal, which copes with any scale but needs to know which side to nudge to.

### Data layout (`src/scene/scene.h`)

Spheres, triangles and materials are three arrays of plain structs, and a
primitive names its material by index. `Scene` owns the arrays; `SceneView` is a
small struct of pointers and counts that the rendering code uses. Milestone 2 can
copy the arrays to the GPU and hand the same code a `SceneView` of GPU pointers.

Rejected: a class per material with virtual functions. Such objects contain a
hidden pointer to CPU code, which is meaningless once copied to the GPU.

### Shared CPU/GPU code

Functions marked `PT_HD` compile for both processors. Comparing CPU and GPU images
then tests the GPU-specific parts, not two separate copies of the math.

### Random numbers and threads

Each (pixel, sample) pair seeds its own small generator (PCG32). OpenMP hands out
image rows to threads, and since no random state is shared, the image is identical
for any number of threads.

### Tests

* Intersection and material functions against hand-computed values.
* **Grey furnace**: a sphere of albedo `a` in surroundings of brightness `E` must
  come out as exactly `a * E`.
* **White furnace**: objects that absorb nothing, in surroundings of brightness 1,
  must average 1. Any light lost or gained in the loop shows up here.
* Same seed, same image.

## Milestone 1b: shadow rays

### Problem

From the middle of the Cornell box floor, a random bounce hits the lamp about 1
time in 50. Most samples return little and a few return a lot, and that
disagreement between samples is what noise is.

### Aiming at the lamps (`src/render/direct_light.h`)

At every matte hit, `sample_direct_light` picks a random lamp and a random point
on it, and sends one *shadow ray* to see whether anything is in the way. If the
view is clear it returns

    (color / pi) * lamp color * cos(surface) * cos(lamp) * lamp area / distance^2 * lamp count

* `color / pi` is the BRDF of a matte surface.
* The cosines, area and distance say how much of the surface's view the lamp
  fills. A random bounce accounts for this by *rarely hitting* small lamps. An aimed
  ray always gets there, so the factor has to be written out.
* `lamp count` is 1 / (probability of picking this lamp).

A "lamp" is one glowing sphere or triangle, so a square lamp counts as two.

This technique is also called next-event estimation.

### New path state (`src/render/trace_path.h`)

Light can now be found at every matte hit, so the loop carries a running total,
`radiance`. It also carries `count_lamps`. After a matte bounce, running into a lamp
must add nothing, because the shadow ray has already covered it. Lamps count when
seen directly by the camera, or after metal or glass, which send no shadow rays.

### Two details that are easy to get wrong

* **The shadow ray must stop just short of the lamp.** The lamp itself sits at the
  end of the ray, and rounding can place that hit slightly before the end. The lamp
  then blocks its own light at random (about 20% of it in the grey furnace test).
  The margin must be larger than the rounding error: near 2, neighbouring floats are
  about 0.0000002 apart, so subtracting 1e-12 changes nothing.
* **Lamps glow on both sides**, so the lamp's cosine uses its absolute value.

### Known weakness: surfaces very close to a lamp

`1 / distance^2` has no upper limit, so a surface almost touching a lamp can return
an enormous value: a *firefly*, one far too bright pixel. The Cornell scene first
had its lamp 0.01 below the ceiling. Typical pixels were much cleaner with shadow
rays, but fireflies from that gap made the overall (RMS) error *worse* than without
them. Building the lamp into the ceiling removes the gap.

The general cure is multiple importance sampling (MIS), which weights both ways of
finding a lamp by how well each suits the situation. Rejected for now to keep the
reference renderer simple.

### Known weakness: bright dots from metal and glass

At low sample counts the Cornell image still has bright dots. They come from paths
that go matte surface -> metal or glass -> lamp. Shadow rays cannot find that light
(glass blocks them, and metal would have to be aimed at just right), so it is still
found by chance, as in 1a: rarely, and at full lamp brightness. Making both balls
matte removes practically all of the dots.

The light is real, and the dots average out into the bright spot under the glass
ball and faint reflections on the walls. They fade with more samples. Rejected:
clamping bright samples, which hides the dots by throwing real light away. A
reference image must not do that. MIS would not help much here either, since a
shadow ray has no way through the glass.

### Test

`--shadow-rays off` brings back milestone 1a. Both methods must give the same
average image, which the tests check on a scene with lamps of different shapes,
sizes and colors.

## Scene format

One item per line; `#` starts a comment. A material must be defined before use.

    image    width height
    camera   from(xyz) look_at(xyz) up(xyz) vertical_field_of_view_in_degrees
    material name lambertian r g b
    material name metal      r g b fuzz
    material name dielectric index_of_refraction
    material name emissive   r g b
    sphere   center(xyz) radius material
    triangle v0(xyz) v1(xyz) v2(xyz) material
    quad     corner(xyz) side_a(xyz) side_b(xyz) material
