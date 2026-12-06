add_executable(hft_bench engine_bench.cpp)
target_link_libraries(hft_bench PRIVATE hft_core)
hft_set_project_options(hft_bench)
