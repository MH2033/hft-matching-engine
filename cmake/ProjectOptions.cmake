function(hft_set_project_options target)
    if(MSVC)
        target_compile_options(${target} PRIVATE
            /W4 /permissive- /Zc:__cplusplus /utf-8
            $<$<BOOL:${HFT_WARNINGS_AS_ERRORS}>:/WX>)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
            -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Woverloaded-virtual
            -Wnull-dereference -Wdouble-promotion -Wimplicit-fallthrough
            $<$<BOOL:${HFT_WARNINGS_AS_ERRORS}>:-Werror>
            $<$<BOOL:${HFT_NATIVE_ARCH}>:-march=native>)
        if(HFT_ENABLE_SANITIZERS)
            set(san -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
            target_compile_options(${target} PRIVATE ${san})
            target_link_options(${target} PRIVATE ${san})
        endif()
    endif()
    set_property(TARGET ${target} PROPERTY INTERPROCEDURAL_OPTIMIZATION ${HFT_ENABLE_LTO})
endfunction()
