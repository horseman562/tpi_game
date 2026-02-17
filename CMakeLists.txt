cmake_minimum_required(VERSION 3.16)
project(game_tpi)

set(CMAKE_CXX_STANDARD 17)

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)

add_executable(game src/main.cpp)

target_include_directories(game PRIVATE ${SDL2_INCLUDE_DIRS})
target_link_libraries(game PRIVATE SDL2::SDL2 SDL2_image::SDL2_image tinyxml2)
