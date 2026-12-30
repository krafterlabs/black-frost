# - Writes the splash images into a C++ header; engine.cmake runs it.
# - The runtime carries its own art, so no game pack can drop or swap it.
# - The order of the names is the order splash.cpp draws by.

set(BFROST_NAMES face rim-0 rim-1 rim-2 rim-3 rim-4 rim-5 spike-left spike-right spike-centre glow wordmark
    sweep-00 sweep-01 sweep-02 sweep-03 sweep-04 sweep-05 sweep-06 sweep-07 sweep-08 sweep-09 sweep-10 sweep-11)
set(BFROST_ARRAYS "")
set(BFROST_LIST "")
set(BFROST_AT 0)
foreach(BFROST_NAME IN LISTS BFROST_NAMES)
    file(READ ${BFROST_ART}/${BFROST_NAME}.png BFROST_BYTES HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," BFROST_BYTES "${BFROST_BYTES}")
    string(APPEND BFROST_ARRAYS "    inline constexpr unsigned char SPLASH_IMAGE_${BFROST_AT}[] = {${BFROST_BYTES}};\n")
    string(APPEND BFROST_LIST "        SPLASH_IMAGE_${BFROST_AT},\n")
    math(EXPR BFROST_AT "${BFROST_AT} + 1")
endforeach()

file(WRITE ${BFROST_HEADER} "#pragma once

#include <span>

namespace bfrost::runtime
{
${BFROST_ARRAYS}
    inline constexpr std::span<const unsigned char> SPLASH_ART[] = {
${BFROST_LIST}    };
}
")
