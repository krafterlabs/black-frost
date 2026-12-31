#ifndef RIME_NOISE_HLSLI
#define RIME_NOISE_HLSLI

float Grain(float2 at) {
    float3 part = frac(at.xyx * 0.1031);
    part += dot(part, part.yzx + 33.33);
    return frac((part.x + part.y) * part.z);
}

float Value(float2 at) {
    float2 base = floor(at);
    float2 part = smoothstep(0.0, 1.0, at - base);
    float near = lerp(Grain(base), Grain(base + float2(1.0, 0.0)), part.x);
    float far = lerp(Grain(base + float2(0.0, 1.0)), Grain(base + float2(1.0, 1.0)), part.x);
    return lerp(near, far, part.y);
}

float2 Slope(float2 at) {
    float2 step = float2(0.35, 0.0);
    return float2(Value(at + step.xy) - Value(at - step.xy), Value(at + step.yx) - Value(at - step.yx));
}

#endif
