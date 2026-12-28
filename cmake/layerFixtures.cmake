# - Deliberately wrong modules, loaded only by the layer tests.
# - They prove the dependency rules still stop a bad module.

if(BFROST_LAYER_FIXTURE STREQUAL "upward")
    bfrost_add_module(high LAYER systems SOURCES src/high.cpp)
    bfrost_add_module(low LAYER core SOURCES src/low.cpp DEPENDS high)
elseif(BFROST_LAYER_FIXTURE STREQUAL "outOfOrder")
    bfrost_add_module(early LAYER core SOURCES src/early.cpp DEPENDS later)
else()
    message(FATAL_ERROR "Unknown BFROST_LAYER_FIXTURE '${BFROST_LAYER_FIXTURE}'")
endif()
