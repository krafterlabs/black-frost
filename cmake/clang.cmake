# - Clang's flags and the warning list.
# - No exceptions or RTTI, and strict warnings catch faults before they run.
# - Warnings are errors here. For MSVC, add msvc.cmake with the same bfrost_warnings.

add_compile_options(
    -ffp-contract=off
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti>")

if(BFROST_KIND STREQUAL "release")
    add_compile_options(
        -ftrivial-auto-var-init=zero
        "-ffile-prefix-map=${PROJECT_SOURCE_DIR}=.")
else()
    add_compile_options(
        -ftrivial-auto-var-init=pattern
        -UNDEBUG)
endif()

if(BFROST_KIND STREQUAL "sanitize")
    add_compile_options(
        -fsanitize=address,undefined
        -fno-sanitize-recover=all
        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

option(BFROST_WERROR "Warnings are errors" ${PROJECT_IS_TOP_LEVEL})

function(bfrost_warnings BFROST_TARGET)
    target_compile_options(${BFROST_TARGET} PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
        -Wshadow
        -Wold-style-cast
        -Wnon-virtual-dtor
        -Woverloaded-virtual
        -Wimplicit-fallthrough
        -Wnull-dereference
        -Wdouble-promotion
        -Wundef
        -Wthread-safety
        -Wframe-larger-than=16384)
    set_target_properties(${BFROST_TARGET} PROPERTIES COMPILE_WARNING_AS_ERROR ${BFROST_WERROR})
endfunction()
