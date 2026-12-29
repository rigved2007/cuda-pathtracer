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

# Everything except main() lives in a library so the tests can call it directly.
add_library(ptcore STATIC
  src/io/image.cpp
  src/render/cpu_renderer.cpp
  src/scene/scene_loader.cpp)
target_include_directories(ptcore PUBLIC src)
target_include_directories(ptcore SYSTEM PRIVATE third_party/stb)
target_compile_options(ptcore PUBLIC -Wall -Wextra)
target_link_libraries(ptcore PRIVATE OpenMP::OpenMP_CXX)

add_executable(pt src/main.cpp)
target_link_libraries(pt PRIVATE ptcore)

enable_testing()
foreach(test_name test_intersection test_materials test_renderer)
  add_executable(${test_name} tests/${test_name}.cpp)
  target_link_libraries(${test_name} PRIVATE ptcore)
  add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()
