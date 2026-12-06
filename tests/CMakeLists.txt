include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    GIT_SHALLOW    TRUE
    FIND_PACKAGE_ARGS NAMES GTest
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(hft_tests
    version_test.cpp
    dispatcher_test.cpp
)
target_include_directories(hft_tests PRIVATE ${PROJECT_SOURCE_DIR}/bench)
target_link_libraries(hft_tests PRIVATE hft_core GTest::gtest_main)
hft_set_project_options(hft_tests)

include(GoogleTest)
gtest_discover_tests(hft_tests)
