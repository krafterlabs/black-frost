#include "common/environment.hlsli"
#include "common/surface.hlsli"

static const float GLOW_BELOW = 0.5;
static const float WATER_BELOW = 0.999;
static const float AMBIENT_STRENGTH = 0.68;
static const float HAZE_START = 0.12;
static const float REFLECTION_FALLOFF = 4.0;
static const float GLINT_SHARPNESS = 180.0;
static const float GLINT_STRENGTH = 1.5;
static const float RIPPLE_HEIGHT = 0.022;
static const float RIPPLE_FADE = 0.006;

float2 Wave(float2 direction, float2 place, float frequency, float speed) {
    return direction * cos(dot(place, direction) * frequency + Eye.w * speed);
}

float3 Ripple(float3 normal, float2 place, float range) {
    float2 slope = Wave(float2(0.80, 0.60), place, 0.21, 1.7);
    slope += Wave(float2(-0.45, 0.89), place, 0.13, 1.3);
    slope += Wave(float2(0.97, -0.26), place, 0.37, 2.3);
    slope += Wave(float2(0.21, 0.98), place, 0.057, 0.9);
    float height = RIPPLE_HEIGHT / (1.0 + range * RIPPLE_FADE);
    return normalize(float3(slope.x, 0.0, slope.y) * height + normal);
}

float4 PixelMain(Surface input) : SV_Target {
    if (Haze.x <= 0.0 || input.Tint.a < GLOW_BELOW) {
        return float4(ToSrgb(input.Tint.rgb), 1.0);
    }

    float3 view = input.World - Eye.xyz;
    float range = length(view);
    float3 ray = view / range;
    float3 normal = normalize(input.Normal);
    bool isWater = input.Tint.a < WATER_BELOW;
    if (isWater) {
        normal = Ripple(normal, input.World.xz, range);
    }

    float3 sun = SunDirection.xyz;
    float3 sunColour = ToLinear(SunColour.rgb);
    float3 ambient = lerp(ToLinear(Horizon.rgb), ToLinear(Zenith.rgb), 0.5 + 0.5 * normal.y) * AMBIENT_STRENGTH;
    float3 colour = input.Tint.rgb * (ambient + sunColour * max(dot(normal, sun), 0.0));
    if (isWater) {
        float3 mirror = reflect(ray, normal);
        float fresnel = pow(saturate(1.0 - dot(-ray, normal)), REFLECTION_FALLOFF);
        colour = lerp(colour, SkyColour(mirror), fresnel);
        colour += sunColour * pow(max(dot(mirror, sun), 0.0), GLINT_SHARPNESS) * GLINT_STRENGTH;
    }

    float haze = smoothstep(Haze.x * HAZE_START, Haze.x, range);
    return float4(ToSrgb(lerp(colour, SkyColour(ray), haze)), 1.0);
}
