# Applies warnings, sanitizers and optimisation settings to a target.
# Usage: hft_set_project_options(<target>)

if(HFT_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT _hft_ipo_ok OUTPUT _hft_ipo_msg LANGUAGES CXX)
    if(NOT _hft_ipo_ok)
        message(WARNING "LTO requested but not supported: ${_hft_ipo_msg}")
    endif()
endif()

function(hft_set_project_options target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4 /permissive- /Zc:__cplusplus /utf-8
            $<$<BOOL:${HFT_WARNINGS_AS_ERRORS}>:/WX>
        )
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic
            -Wshadow -Wconversion -Wsign-conversion
            -Wnon-virtual-dtor -Wold-style-cast -Wcast-align
            -Woverloaded-virtual -Wnull-dereference -Wdouble-promotion
            -Wimplicit-fallthrough
            $<$<BOOL:${HFT_WARNINGS_AS_ERRORS}>:-Werror>
        )

        if(HFT_NATIVE_ARCH)
            target_compile_options(${target} PRIVATE -march=native -mtune=native)
        endif()

        if(HFT_ENABLE_SANITIZERS)
            set(_san -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
            target_compile_options(${target} PRIVATE ${_san})
            target_link_options(${target} PRIVATE ${_san})
        endif()
    endif()

    if(HFT_ENABLE_LTO AND _hft_ipo_ok)
        set_property(TARGET ${target} PROPERTY INTERPROCEDURAL_OPTIMIZATION ON)
    endif()
endfunction()
