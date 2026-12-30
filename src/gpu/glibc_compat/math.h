#pragma once

// Works around a clash between CUDA 12.9 and Linux systems with glibc 2.42 or newer,
// such as Ubuntu 26.04. Both declare functions named rsqrt, sinpi and cospi, in ways
// the compiler rejects as contradictory.
//
// CMake puts this directory first on the CUDA include path, so nvcc finds this file
// when it looks for <math.h>. It loads the real math.h with the clashing names
// changed, which leaves CUDA's versions as the only ones. We use neither. On older
// systems, where glibc has no such functions, it has no effect.

#define cospi glibc_cospi
#define sinpi glibc_sinpi
#define rsqrt glibc_rsqrt

// glibc declares each function once per number type (rsqrtf, rsqrtl, ...), and looks
// up a marker saying whether that version has SIMD support. The new names have none.
#define __DECL_SIMD_glibc_cospi
#define __DECL_SIMD_glibc_cospif
#define __DECL_SIMD_glibc_cospil
#define __DECL_SIMD_glibc_cospif32
#define __DECL_SIMD_glibc_cospif64
#define __DECL_SIMD_glibc_cospif128
#define __DECL_SIMD_glibc_cospif32x
#define __DECL_SIMD_glibc_cospif64x

#define __DECL_SIMD_glibc_sinpi
#define __DECL_SIMD_glibc_sinpif
#define __DECL_SIMD_glibc_sinpil
#define __DECL_SIMD_glibc_sinpif32
#define __DECL_SIMD_glibc_sinpif64
#define __DECL_SIMD_glibc_sinpif128
#define __DECL_SIMD_glibc_sinpif32x
#define __DECL_SIMD_glibc_sinpif64x

#define __DECL_SIMD_glibc_rsqrt
#define __DECL_SIMD_glibc_rsqrtf
#define __DECL_SIMD_glibc_rsqrtl
#define __DECL_SIMD_glibc_rsqrtf32
#define __DECL_SIMD_glibc_rsqrtf64
#define __DECL_SIMD_glibc_rsqrtf128
#define __DECL_SIMD_glibc_rsqrtf32x
#define __DECL_SIMD_glibc_rsqrtf64x

#include_next <math.h>

#undef cospi
#undef sinpi
#undef rsqrt
