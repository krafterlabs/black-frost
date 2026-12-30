# - Writes the splash frames and sound into C++ files; engine.cmake runs it.
# - The runtime carries its own splash, so no game pack can drop or swap it.
# - Frames play in the order of their file names, frame-000.jpg first; sound.wav plays once.

# Appends one file to BFROST_ARRAYS as the byte array of that name.
function(bfrost_embed file name)
    file(READ ${file} bytes HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
    set(BFROST_ARRAYS "${BFROST_ARRAYS}    static const unsigned char ${name}[] = {${bytes}};\n" PARENT_SCOPE)
endfunction()

file(GLOB BFROST_FRAMES ${BFROST_ART}/frame-*.jpg)
list(SORT BFROST_FRAMES)
if(NOT BFROST_FRAMES)
    message(FATAL_ERROR "no splash frames in ${BFROST_ART}")
endif()

set(BFROST_ARRAYS "")
set(BFROST_LIST "")
set(BFROST_AT 0)
foreach(BFROST_FRAME IN LISTS BFROST_FRAMES)
    bfrost_embed(${BFROST_FRAME} SPLASH_FRAME_${BFROST_AT})
    string(APPEND BFROST_LIST "        SPLASH_FRAME_${BFROST_AT},\n")
    math(EXPR BFROST_AT "${BFROST_AT} + 1")
endforeach()
bfrost_embed(${BFROST_ART}/sound.wav SPLASH_WAVE)

file(WRITE ${BFROST_MADE}/splashArt.h "#pragma once

#include <span>

namespace bfrost::runtime
{
    extern const std::span<const std::span<const unsigned char>> SPLASH_FRAMES;
    extern const std::span<const unsigned char> SPLASH_SOUND;
}
")

file(WRITE ${BFROST_MADE}/splashArt.cpp "#include <splash/splashArt.h>

namespace bfrost::runtime
{
${BFROST_ARRAYS}
    static const std::span<const unsigned char> FRAME_LIST[] = {
${BFROST_LIST}    };

    const std::span<const std::span<const unsigned char>> SPLASH_FRAMES{FRAME_LIST};
    const std::span<const unsigned char> SPLASH_SOUND{SPLASH_WAVE};
}
")
