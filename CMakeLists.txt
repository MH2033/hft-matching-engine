cmake_minimum_required(VERSION 3.28)
project(hft_matching_engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(HFT_BUILD_TESTS        "Build unit tests"              ${PROJECT_IS_TOP_LEVEL})
option(HFT_BUILD_BENCH        "Build benchmarks"              ${PROJECT_IS_TOP_LEVEL})
option(HFT_WARNINGS_AS_ERRORS "Treat warnings as errors"      OFF)
option(HFT_ENABLE_SANITIZERS  "Enable ASan + UBSan"           OFF)
option(HFT_NATIVE_ARCH        "Build with -march=native"      OFF)
option(HFT_ENABLE_LTO         "Enable link-time optimisation" OFF)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(ProjectOptions)
include(Format)

add_library(hft_core src/orderbook.cpp src/version.cpp
    src/dispatcher.cpp)
target_include_directories(hft_core PUBLIC include)
hft_set_project_options(hft_core)

add_executable(hft_engine app/main.cpp)
target_link_libraries(hft_engine PRIVATE hft_core)
hft_set_project_options(hft_engine)

if(HFT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(HFT_BUILD_BENCH)
    add_subdirectory(bench)
endif()
