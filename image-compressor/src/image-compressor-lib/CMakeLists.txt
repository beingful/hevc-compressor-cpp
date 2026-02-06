add_executable(image-compressor-lib
    src/main.cpp
    src/image/file.cpp
    src/image/image_reader.cpp
    src/image/image_saver.cpp
    src/image/rgb_encoder.cpp
    src/image/rgb_decoder.cpp
    src/image/i420_encoder.cpp
    src/image/i420_decoder.cpp
    src/image/stb_image_impl.cpp
    src/image/hevc_encoder.cpp
    src/image/hevc_decoder.cpp)

set_target_properties(image-compressor-lib PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON)
target_compile_options(image-compressor-lib PRIVATE "-stdlib=libc++")    
target_compile_definitions(image-compressor-lib PRIVATE PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}")

target_include_directories(image-compressor-lib PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../x265/source)
target_include_directories(image-compressor-lib PRIVATE ${CMAKE_CURRENT_LIST_DIR}/../libde265)
target_include_directories(image-compressor-lib PRIVATE ${CMAKE_BINARY_DIR}/src/libde265)

target_link_libraries(image-compressor-lib PRIVATE x265-static)
target_link_libraries(image-compressor-lib PRIVATE de265)
