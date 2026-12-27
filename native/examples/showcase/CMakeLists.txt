# The example application: cmake -S native/examples/showcase -B build && cmake --build build && build/showcase
# It draws with raylib (zlib licence), which is downloaded. The library itself needs none of this.
cmake_minimum_required(VERSION 3.20)
project(AppDimensGamesShowcase LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUSTOMIZE_BUILD OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
  URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e)
FetchContent_MakeAvailable(raylib)

set(APPDIMENS_GAMES_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(../.. appdimens EXCLUDE_FROM_ALL)

add_executable(showcase main.cpp scene.cpp custom.c)
target_link_libraries(showcase PRIVATE raylib appdimens_games_headers)
# The OpenGL functions that raylib loads, so that the example does not need a second loader.
target_include_directories(showcase PRIVATE ${raylib_SOURCE_DIR}/src/external)
target_compile_definitions(showcase PRIVATE SHOWCASE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(NOT MSVC)
  target_compile_options(showcase PRIVATE -Wall -Wextra)
endif()
