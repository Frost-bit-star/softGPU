cmake_minimum_required(VERSION 3.10)
project(softgpu C)

set(CMAKE_C_STANDARD 11)

add_executable(softgpu
    src/main.c
    src/framebuffer.c
    src/shader_interp.c
    src/pipeline.c
    src/command.c
    src/device.c
    src/threadpool.c
    src/json_parser.c
    src/rasterizer.c
)

target_include_directories(softgpu PRIVATE include)
target_link_libraries(softgpu pthread m)
target_compile_options(softgpu PRIVATE -O2 -Wall -Wextra)

install(TARGETS softgpu DESTINATION bin)
