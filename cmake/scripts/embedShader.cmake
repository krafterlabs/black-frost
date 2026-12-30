# - Writes one generated GLSL file into a C++ header; shaders.cmake runs it.
# - The program carries its shaders, so none can be missing or edited at run time.
# - Runs as a script, so it repeats only when the shader changes.

file(READ ${BFROST_GLSL} BFROST_TEXT)
string(TOUPPER ${BFROST_NAME} BFROST_UPPER)
file(WRITE ${BFROST_HEADER} "#pragma once

namespace bfrost::shaders {

    inline constexpr const char* ${BFROST_UPPER} = R\"glsl(${BFROST_TEXT})glsl\";

}
")
