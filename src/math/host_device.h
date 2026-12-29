#pragma once

// Marks a function that must run on both the CPU and the GPU.
// nvcc needs the two keywords to compile a function for both; an ordinary C++
// compiler has never heard of them, so there the macro expands to nothing.
#ifdef __CUDACC__
#define PT_HD __host__ __device__
#else
#define PT_HD
#endif
