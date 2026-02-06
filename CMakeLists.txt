cmake_minimum_required(VERSION 3.31)
project(gpu_hooker)

set(CMAKE_CXX_STANDARD 17)

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(gpu_hooker
    main.cpp
    src/framebuffer_capture.cpp
    src/png_writer.cpp
)
if(WIN32)
    target_link_libraries(gpu_hooker PRIVATE d3d11 dxgi windowscodecs)
endif()
