# - Writes the splash picture and sound into a C++ header; engine.cmake runs it.
# - The runtime carries its own splash, so no game pack can drop or swap it.
# - Reads splash.png and sound.wav.

set(BFROST_ARRAYS "")
foreach(BFROST_PAIR "PICTURE splash.png" "SOUND sound.wav")
    separate_arguments(BFROST_PAIR UNIX_COMMAND "${BFROST_PAIR}")
    list(GET BFROST_PAIR 0 BFROST_NAME)
    list(GET BFROST_PAIR 1 BFROST_FILE)
    file(READ ${BFROST_ART}/${BFROST_FILE} BFROST_BYTES HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," BFROST_BYTES "${BFROST_BYTES}")
    string(APPEND BFROST_ARRAYS "    inline constexpr unsigned char SPLASH_${BFROST_NAME}[] = {${BFROST_BYTES}};\n")
endforeach()

file(WRITE ${BFROST_HEADER} "#pragma once

namespace bfrost::runtime
{
${BFROST_ARRAYS}}
")
