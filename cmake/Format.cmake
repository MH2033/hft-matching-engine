find_program(CLANG_FORMAT_EXE NAMES clang-format clang-format-21 clang-format-20 clang-format-19 clang-format-18)
if(NOT CLANG_FORMAT_EXE)
    return()
endif()

file(GLOB_RECURSE HFT_FORMAT_SOURCES CONFIGURE_DEPENDS
    ${PROJECT_SOURCE_DIR}/include/*.hpp
    ${PROJECT_SOURCE_DIR}/src/*.[ch]pp
    ${PROJECT_SOURCE_DIR}/app/*.[ch]pp
    ${PROJECT_SOURCE_DIR}/tests/*.[ch]pp)

add_custom_target(format COMMAND ${CLANG_FORMAT_EXE} -i ${HFT_FORMAT_SOURCES} VERBATIM)
add_custom_target(format-check COMMAND ${CLANG_FORMAT_EXE} --dry-run --Werror ${HFT_FORMAT_SOURCES} VERBATIM)
