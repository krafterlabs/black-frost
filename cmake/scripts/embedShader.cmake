# - Writes one generated GLSL file into a C++ header; shaders.cmake runs it.
# - The program carries its shaders, so none can be missing or edited at run time.
# - Bytes, not one text: a compiler need not accept a string literal over 65,536 characters.

file(READ ${BFROST_GLSL} BFROST_HEX HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "'\\\\x\\1'," BFROST_BYTES "${BFROST_HEX}")
string(TOUPPER ${BFROST_NAME} BFROST_UPPER)
file(WRITE ${BFROST_HEADER} "#pragma once

namespace bfrost::shaders {

    inline constexpr char ${BFROST_UPPER}[] = {${BFROST_BYTES}0};

}
")
