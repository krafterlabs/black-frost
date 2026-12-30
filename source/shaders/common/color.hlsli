#ifndef BFROST_COLOR_HLSLI
#define BFROST_COLOR_HLSLI

static const float GAMMA = 2.2;

float3 ToLinear(float3 colour) {
    return pow(max(colour, 0.0), (float3)GAMMA);
}

float3 ToSrgb(float3 colour) {
    return pow(max(colour, 0.0), (float3)(1.0 / GAMMA));
}

#endif
