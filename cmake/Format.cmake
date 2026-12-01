# Adds `format` (rewrite in place) and `format-check` (fail on diff) targets
# when clang-format is available.

find_program(CLANG_FORMAT_EXE
    NAMES clang-format clang-format-21 clang-format-20 clang-format-19 clang-format-18
)

if(NOT CLANG_FORMAT_EXE)
    message(STATUS "clang-format not found; 'format' targets disabled")
    return()
endif()

file(GLOB_RECURSE HFT_FORMAT_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/include/*.hpp"
    "${PROJECT_SOURCE_DIR}/src/*.cpp"
    "${PROJECT_SOURCE_DIR}/src/*.hpp"
    "${PROJECT_SOURCE_DIR}/app/*.cpp"
    "${PROJECT_SOURCE_DIR}/tests/*.cpp"
    "${PROJECT_SOURCE_DIR}/tests/*.hpp"
)

add_custom_target(format
    COMMAND ${CLANG_FORMAT_EXE} -i --style=file ${HFT_FORMAT_SOURCES}
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    COMMENT "Formatting sources with clang-format"
    VERBATIM
)

add_custom_target(format-check
    COMMAND ${CLANG_FORMAT_EXE} --dry-run --Werror --style=file ${HFT_FORMAT_SOURCES}
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    COMMENT "Checking formatting with clang-format"
    VERBATIM
)
