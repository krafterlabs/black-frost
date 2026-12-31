#include "common/environment.hlsli"
#include "common/screen.hlsli"

static const float SUN_EDGE_OUTER = 0.9993;
static const float SUN_EDGE_INNER = 0.9996;
static const float SUN_DISC_STRENGTH = 6.0;
static const float SUN_HALO_SHARPNESS = 300.0;
static const float SUN_HALO_STRENGTH = 0.7;
float4 PixelMain(float4 pixel : SV_Position) : SV_Target {
    float3 ray = ScreenRay(pixel.xy);
    float toSun = max(dot(ray, SunDirection.xyz), 0.0);
    float disc = smoothstep(SUN_EDGE_OUTER, SUN_EDGE_INNER, toSun) * SUN_DISC_STRENGTH;
    float halo = pow(toSun, SUN_HALO_SHARPNESS) * SUN_HALO_STRENGTH;
    float3 sunColour = ToLinear(SunColour.rgb);
    float3 colour = CloudedSky(ray) + sunColour * (disc + halo);
    return float4(ToSrgb(ToneMap(colour)), 1.0);
}
