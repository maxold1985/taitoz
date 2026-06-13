cmake_minimum_required(VERSION 3.20)
project(typezero_msvc2022_part11_expanded LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /permissive- /EHsc /MP /D_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(typezero_core
    src/AtaHdd.cpp
    src/Debugger.cpp
    src/HomebrewAssembler.cpp
    src/Nvram.cpp
    src/Ppc603eCore.cpp
    src/Tcg020Agp.cpp
    src/Tmp95IoHle.cpp
    src/TypeZeroMachine.cpp
    src/TypeZeroMemoryMap.cpp
)

target_include_directories(typezero_core PUBLIC include)

add_executable(typezero_part11_demo examples/typezero_part11_demo.cpp)
target_link_libraries(typezero_part11_demo PRIVATE typezero_core)

add_executable(typezero_part11_cpu_tests examples/typezero_part11_cpu_tests.cpp)
target_link_libraries(typezero_part11_cpu_tests PRIVATE typezero_core)

add_executable(typezero_part11_gpu_tests examples/typezero_part11_gpu_tests.cpp)
target_link_libraries(typezero_part11_gpu_tests PRIVATE typezero_core)
