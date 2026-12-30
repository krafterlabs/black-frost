#include "common/environment.hlsli"
#include "common/surface.hlsli"

static const float PI = 3.14159265;
static const float GLOW_BELOW = 0.5;
static const float WATER_BELOW = 0.999;
static const float SUN_INTENSITY = 3.0;
static const float SKY_AMBIENT = 1.15;
static const float GROUND_AMBIENT = 0.22;
static const float LAND_ROUGHNESS = 0.8;
static const float WATER_ROUGHNESS = 0.14;
static const float LAND_F0 = 0.04;
static const float WATER_F0 = 0.02;
static const float HAZE_EDGE = 0.55;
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

float Schlick(float f0, float cosine) {
    return f0 + (1.0 - f0) * pow(saturate(1.0 - cosine), 5.0);
}

float Specular(float3 normal, float3 view, float3 light, float roughness, float f0) {
    float3 half_ = normalize(view + light);
    float alpha = roughness * roughness;
    float facing = saturate(dot(normal, half_));
    float spread = facing * facing * (alpha * alpha - 1.0) + 1.0;
    float distribution = alpha * alpha / (PI * spread * spread);
    float k = alpha * 0.5;
    float toView = max(dot(normal, view), 0.05);
    float toLight = saturate(dot(normal, light));
    float shadowing = 0.25 / ((toView * (1.0 - k) + k) * (toLight * (1.0 - k) + k));
    return distribution * shadowing * Schlick(f0, dot(view, half_)) * PI;
}

float HazeAmount(float3 ray, float range) {
    float climb = ray.y * range * Haze.z;
    float thinning = abs(climb) > 0.001 ? (1.0 - exp(-climb)) / climb : 1.0;
    float depth = Haze.y * exp(-max(Eye.y, 0.0) * Haze.z) * range * thinning;
    return max(1.0 - exp(-depth), smoothstep(Haze.x * HAZE_EDGE, Haze.x * 1.15, range));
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
    float3 sunLight = ToLinear(SunColour.rgb) * SUN_INTENSITY * saturate(dot(normal, sun));
    float3 bounce = ToLinear(Horizon.rgb) * GROUND_AMBIENT;
    float3 ambient = lerp(bounce, lerp(ToLinear(Zenith.rgb), ToLinear(Horizon.rgb), 0.3) * SKY_AMBIENT + bounce, 0.5 + 0.5 * normal.y);
    float3 albedo = ToLinear(input.Tint.rgb);
    float f0 = isWater ? WATER_F0 : LAND_F0;
    float roughness = isWater ? WATER_ROUGHNESS : LAND_ROUGHNESS;
    float3 gloss = Specular(normal, -ray, sun, roughness, f0) * sunLight;
    float3 colour = albedo * (ambient + sunLight) + gloss;
    if (isWater) {
        float3 mirror = reflect(ray, normal);
        mirror.y = abs(mirror.y);
        float fresnel = Schlick(f0, dot(-ray, normal));
        colour = lerp(albedo * (ambient + sunLight), SkyColour(mirror), fresnel) + gloss;
    }

    float3 air = SkyColour(normalize(float3(ray.x, max(ray.y, 0.04), ray.z)));
    return float4(ToSrgb(ToneMap(lerp(colour, air, HazeAmount(ray, range)))), 1.0);
}
