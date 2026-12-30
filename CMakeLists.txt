cmake_minimum_required(VERSION 3.25)
project(cuda_pathtracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# An unoptimized path tracer is unusably slow, so default to Release.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(OpenMP REQUIRED)

# The GPU renderers are left out if there is no CUDA compiler, so the CPU renderer
# still builds on any machine.
find_program(PT_NVCC nvcc HINTS /usr/local/cuda/bin)
if(PT_NVCC)
  include(cmake/setup_cuda.cmake)
else()
  message(STATUS "nvcc not found: building the CPU renderer only")
endif()

# Everything except main() lives in a library so the tests can call it directly.
add_library(ptcore STATIC
  src/io/image.cpp
  src/render/cpu_renderer.cpp
  src/scene/scene_loader.cpp)
target_include_directories(ptcore PUBLIC src)
target_include_directories(ptcore SYSTEM PRIVATE third_party/stb)
target_compile_options(ptcore PUBLIC $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra>)
target_link_libraries(ptcore PRIVATE OpenMP::OpenMP_CXX)

set(test_names test_intersection test_materials test_renderer)
if(PT_NVCC)
  target_sources(ptcore PRIVATE src/gpu/megakernel.cu)
  target_compile_definitions(ptcore PUBLIC PT_HAS_CUDA)
  list(APPEND test_names test_gpu)
endif()

add_executable(pt src/main.cpp)
target_link_libraries(pt PRIVATE ptcore)

enable_testing()
foreach(test_name ${test_names})
  add_executable(${test_name} tests/${test_name}.cpp)
  target_link_libraries(${test_name} PRIVATE ptcore)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
if(TARGET test_gpu)
  set_tests_properties(test_gpu PROPERTIES SKIP_RETURN_CODE 77)  # No GPU present.
endif()
