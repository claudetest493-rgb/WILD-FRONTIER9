cmake_minimum_required(VERSION 3.20)

project(WILD_FRONTIER9 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)
find_package(SDL2 CONFIG QUIET)

if(TARGET SDL2::SDL2)
    set(WF_SDL_TARGET SDL2::SDL2)
elseif(TARGET SDL2::SDL2-static)
    set(WF_SDL_TARGET SDL2::SDL2-static)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    set(WF_SDL_TARGET PkgConfig::SDL2)
endif()

add_executable(wild_frontier src/main.cpp)
target_link_libraries(wild_frontier PRIVATE ${WF_SDL_TARGET} OpenGL::GL)

# SDL2's Windows entry-point shim is provided as a separate target by vcpkg.
if(TARGET SDL2::SDL2main)
    target_link_libraries(wild_frontier PRIVATE SDL2::SDL2main)
endif()

if(MSVC)
    target_compile_options(wild_frontier PRIVATE /W4 /permissive-)
else()
    target_compile_options(wild_frontier PRIVATE -Wall -Wextra -Wpedantic)
endif()
