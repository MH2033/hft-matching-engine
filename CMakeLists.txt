cmake_minimum_required(VERSION 3.28)

project(hft_matching_engine
    VERSION 0.1.0
    DESCRIPTION "Low-latency order matching engine"
    LANGUAGES CXX
)

# ---------------------------------------------------------------------------
# Language standard
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(HFT_BUILD_TESTS        "Build unit tests"                       ${PROJECT_IS_TOP_LEVEL})
option(HFT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors"      OFF)
option(HFT_ENABLE_SANITIZERS  "Enable ASan + UBSan (Debug builds)"     OFF)
option(HFT_NATIVE_ARCH        "Optimise for the host CPU (-march=native)" OFF)
option(HFT_ENABLE_LTO         "Enable link-time optimisation"          OFF)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(ProjectOptions)
include(Format)

# ---------------------------------------------------------------------------
# Core library
# ---------------------------------------------------------------------------
add_library(hft_core
    src/version.cpp
)
add_library(hft::core ALIAS hft_core)

target_include_directories(hft_core
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(hft_core PUBLIC cxx_std_23)
hft_set_project_options(hft_core)

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(hft_engine app/main.cpp)
target_link_libraries(hft_engine PRIVATE hft::core)
hft_set_project_options(hft_engine)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(HFT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS hft_core hft_engine
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
