cmake_minimum_required(VERSION 4.2)
project(image-compressor)

set(CMAKE_CXX_STANDARD 20)
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(src/x265/source)
add_subdirectory(src/libde265)
add_subdirectory(src/image-compressor-lib)
