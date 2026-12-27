# Opens real windows and checks that window.h follows them. Needs a display (xvfb-run) and the GLFW and SDL 2 packages.
#   cmake -S native/tests/window -B build && cmake --build build && xvfb-run ctest --test-dir build --output-on-failure
cmake_minimum_required(VERSION 3.20)
project(AppDimensGamesWindowTests LANGUAGES C CXX)
enable_testing()
include(FetchContent)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW REQUIRED IMPORTED_TARGET glfw3)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

# Only what opens a window.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
foreach(part AUDIO CAMERA GPU HAPTIC HIDAPI JOYSTICK RENDER SENSOR VULKAN)
  set(SDL_${part} OFF CACHE BOOL "" FORCE)
endforeach()
FetchContent_Declare(SDL3
  URL https://github.com/libsdl-org/SDL/releases/download/release-3.2.0/SDL3-3.2.0.tar.gz
  URL_HASH SHA256=bf308f92c5688b1479faf5cfe24af72f3cd4ce08d0c0670d6ce55bc2ec1e9a5e)
FetchContent_MakeAvailable(SDL3)

function(window_test name library definition)
  add_executable(${name} test_window.c)
  set_target_properties(${name} PROPERTIES C_STANDARD 99 C_EXTENSIONS OFF)
  target_compile_options(${name} PRIVATE -Wall -Wextra -Werror -pedantic)
  target_compile_definitions(${name} PRIVATE ${definition})
  target_include_directories(${name} PRIVATE ../../include)
  target_link_libraries(${name} PRIVATE ${library} m)
  add_test(NAME ${name} COMMAND ${name})
endfunction()
window_test(window_glfw PkgConfig::GLFW USE_GLFW)
window_test(window_sdl2 PkgConfig::SDL2 USE_SDL2)
window_test(window_sdl3 SDL3::SDL3-static USE_SDL3)

# The header is also C++.
add_library(window_cpp OBJECT window.cpp)
target_compile_features(window_cpp PRIVATE cxx_std_17)
target_compile_options(window_cpp PRIVATE -Wall -Wextra -Werror)
target_include_directories(window_cpp PRIVATE ../../include)
target_link_libraries(window_cpp PRIVATE PkgConfig::GLFW)
