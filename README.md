# cuda-pathtracer

![Cornell-style box with a metal and a glass sphere](docs/renders/cornell.png)

*400x400, 1024 samples per pixel, CPU renderer.*

A path tracer built in steps, from a plain CPU renderer to a wavefront path tracer
in CUDA, with each step measured against the one before. The code is written to be
read: [docs/DESIGN.md](docs/DESIGN.md) explains every milestone alongside it.

## Status

- [x] **1. CPU reference renderer**: spheres and triangles, matte, metal, glass and
  glowing materials, Russian roulette, shadow rays
- [x] **2. CUDA megakernel**: the same path tracer on the GPU, one thread per path
- [ ] 3. Meshes and a CPU-built SAH BVH
- [ ] 4. LBVH built on the GPU
- [ ] 5. Wavefront path tracer
- [ ] 6. Benchmarks and profiling

`--mode cpu` and `--mode megakernel` work so far, both with `--bvh none`.

## Build and run

Needs Linux (or WSL), CMake 3.25+, Ninja or Make, and a C++17 compiler with OpenMP.
The GPU renderer also needs an NVIDIA GPU and the CUDA toolkit (developed with 12.9,
which needs GCC 14 or older; `g++-14` is picked automatically if your default is
newer). Without CUDA, only the CPU renderer is built.

```bash
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/pt --scene scenes/cornell.scene --mode megakernel --spp 1024 --out cornell.png
```

| Option | Values | Default |
|---|---|---|
| `--scene` | scene file ([format](docs/DESIGN.md#scene-format)) | required |
| `--spp` | samples per pixel | 64 |
| `--mode` | `cpu`, `megakernel` | `cpu` |
| `--bvh` | `none` | `none` |
| `--shadow-rays` | `on`, `off` | `on` |
| `--seed` | whole number | 0 |
| `--out` | PNG file | `img.png` |

## Results

The benchmark suite (milestone 6) has not been run yet. This table will only ever contain measured numbers.

| Scene | Triangles | Mode | BVH | Render ms | Mrays/s | BVH build ms |
|---|---|---|---|---|---|---|

## References

- J. Kajiya, *The Rendering Equation*, SIGGRAPH 1986
- T. Möller and B. Trumbore, *Fast, Minimum Storage Ray/Triangle Intersection*, 1997
- C. Schlick, *An Inexpensive BRDF Model for Physically-based Rendering*, 1994
- M. O'Neill, *PCG: A Family of Simple Fast Space-Efficient Statistically Good
  Algorithms for Random Number Generation*, 2014
- J. Salmon et al., *Parallel Random Numbers: As Easy as 1, 2, 3* (Philox), 2011

## License

[MIT](LICENSE). `third_party/stb` is public domain.
