# Turns on the CUDA language. Kept out of the main file because most of this deals
# with compiler and system versions that are newer than CUDA 12.9 expects.

set(CMAKE_CUDA_COMPILER ${PT_NVCC})

# nvcc uses an ordinary C++ compiler for the CPU half of a .cu file. Version 12.9
# rejects GCC 15 and later, so hand it GCC 14 if that is installed.
if(NOT DEFINED CMAKE_CUDA_HOST_COMPILER AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
   AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)
  find_program(PT_GCC14 g++-14)
  if(PT_GCC14)
    set(CMAKE_CUDA_HOST_COMPILER ${PT_GCC14})
  endif()
endif()

# See the comment in glibc_compat/math.h.
string(APPEND CMAKE_CUDA_FLAGS_INIT " -I${CMAKE_SOURCE_DIR}/src/gpu/glibc_compat")

# By default, only generate code for the GPU in this machine.
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
  set(CMAKE_CUDA_ARCHITECTURES native)
endif()

enable_language(CUDA)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
