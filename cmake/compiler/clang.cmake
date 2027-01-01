# - Clang's flags and the warning list, as bfrost_warnings.
# - Catches faults at compile time, and bans exceptions and RTTI.
# - Another compiler gets its own file with the same function, so nothing else changes.

add_compile_options(
    -ffp-contract=off
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti>")

if(BFROST_OPTIMIZED OR DEFINED ENV{BFROST_ARCHIVE})
    add_compile_options("-ffile-prefix-map=${PROJECT_SOURCE_DIR}=.")
endif()
if(BFROST_OPTIMIZED)
    add_compile_options(-ftrivial-auto-var-init=zero)
else()
    add_compile_options(-ftrivial-auto-var-init=pattern)
endif()
if(BFROST_DEVELOPMENT)
    add_compile_options(-UNDEBUG)
endif()

option(BFROST_WERROR "Warnings are errors" ${PROJECT_IS_TOP_LEVEL})

# Gives a target our strict warnings.
function(bfrost_warnings target)
    target_compile_options(${target} PRIVATE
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
        -Wunreachable-code
        -Wmissing-prototypes
        -Wcast-align
        -Wextra-semi
        -Wcomma
        -Wframe-larger-than=16384)
    set_target_properties(${target} PROPERTIES COMPILE_WARNING_AS_ERROR ${BFROST_WERROR})
endfunction()
