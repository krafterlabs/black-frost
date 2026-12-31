#include "common/environment.hlsli"
#include "common/surface.hlsli"

static const float PI = 3.14159265;
static const float GLOW_BELOW = 0.5;
static const float WATER_BELOW = 0.9;
static const float FALLS_BELOW = 0.990;
static const float FOLIAGE_BELOW = 0.994;
static const float TERRAIN_BELOW = 0.998;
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
static const float CHOP_HEIGHT = 0.22;
static const float BUMP_HEIGHT = 0.55;
static const float BUMP_FADE = 0.004;
static const float GROUND_DEPTH = 1.5;
static const float CRAG_HEIGHT = 0.6;
static const float SNOW_LINE = 430.0;
static const float TREE_LINE = 260.0;
static const float3 TRAIL = float3(0.34, 0.22, 0.12);
static const float3 FALLS_DEEP = float3(0.16, 0.30, 0.38);
static const float3 FALLS_WHITE = float3(0.82, 0.88, 0.95);
static const float3 SNOW = float3(0.80, 0.84, 0.93);
static const float3 FOAM = float3(0.72, 0.70, 0.68);
static const float3 DEEP_WATER = float3(0.006, 0.030, 0.042);
static const float3 MUD = float3(0.162, 0.127, 0.089);
static const float3 SAND = float3(0.402, 0.305, 0.168);
static const float3 GRASS = float3(0.107, 0.216, 0.048);
static const float3 MEADOW = float3(0.288, 0.231, 0.061);
static const float3 FOREST = float3(0.030, 0.085, 0.036);
static const float3 SCREE = float3(0.238, 0.188, 0.138);
static const float3 ROCK = float3(0.175, 0.133, 0.117);

float2 Wave(float2 direction, float2 place, float frequency, float speed) {
    return direction * cos(dot(place, direction) * frequency + Eye.w * speed);
}

float3 Ripple(float3 normal, float2 place, float range) {
    float2 slope = Wave(float2(0.80, 0.60), place, 0.21, 1.7);
    slope += Wave(float2(-0.45, 0.89), place, 0.13, 1.3);
    slope += Wave(float2(0.97, -0.26), place, 0.37, 2.3);
    slope += Wave(float2(0.21, 0.98), place, 0.057, 0.9);
    float2 drift = float2(Eye.w * 0.35, Eye.w * 0.22);
    float2 chop = Slope(place * 0.09 + drift) + Slope(place * 0.31 - drift * 1.7) * 0.6;
    float fade = 1.0 / (1.0 + range * RIPPLE_FADE);
    float2 tilt = (slope * RIPPLE_HEIGHT + chop * CHOP_HEIGHT) * fade;
    return normalize(float3(tilt.x, 0.0, tilt.y) + normal);
}

float Triplanar(float3 place, float3 weight, float scale) {
    return Value(place.zy * scale) * weight.x + Value(place.xz * scale) * weight.y + Value(place.xy * scale) * weight.z;
}

float3 Ground(float4 tint, float3 place, out float3 normal, float range) {
    float3 packed = ToSrgb(tint.rgb);
    float2 lean = packed.rg * 2.0 - 1.0;
    normal = normalize(float3(lean.x, sqrt(saturate(1.0 - dot(lean, lean))), lean.y));
    float3 weight = pow(abs(normal), 4.0);
    weight /= weight.x + weight.y + weight.z;
    float near = 1.0 / (1.0 + range * BUMP_FADE);
    float broad = Triplanar(place, weight, 0.025);
    float fine = Triplanar(place, weight, 0.21) - 0.5;
    float grit = Triplanar(place, weight, 0.9) - 0.5;
    float strata = Value(float2(place.y * 0.18, broad * 4.0)) - 0.5;
    float height = place.y + (broad - 0.5) * 60.0 + fine * 8.0;
    float patch = packed.b + fine * 0.25;

    float3 albedo = lerp(GRASS, MEADOW, smoothstep(0.55, 0.75, patch));
    albedo = lerp(albedo, MEADOW, smoothstep(TREE_LINE - 45.0, TREE_LINE, height));
    albedo = lerp(albedo, SCREE, smoothstep(TREE_LINE, TREE_LINE + 45.0, height));
    float canopy = smoothstep(0.38, 0.62, Value(place.xz * 0.085) * 0.65 + Value(place.xz * 0.23) * 0.35);
    float wooded = smoothstep(8.0, 30.0, height) * (1.0 - smoothstep(TREE_LINE - 30.0, TREE_LINE, height));
    wooded *= (1.0 - smoothstep(0.45, 0.62, packed.b)) * smoothstep(120.0, 420.0, range);
    albedo = lerp(albedo, FOREST, canopy * wooded);
    albedo = lerp(SAND, albedo, smoothstep(5.0, 11.0, place.y + fine * 4.0));
    albedo = lerp(MUD, albedo, smoothstep(1.5, 4.0, place.y + fine * 2.0));

    float steep = 1.0 - smoothstep(0.58, 0.80, normal.y + fine * 0.2);
    float gully = Triplanar(float3(place.x, place.y * 0.12, place.z), weight, 0.055) - 0.5;
    float ledge = smoothstep(0.52, 0.68, Value(float2((place.x + place.z) * 0.022, place.y * 0.075 + broad * 3.0)));
    albedo = lerp(albedo, ROCK * (1.0 + strata * 0.6 + gully * 1.1), steep);
    albedo = lerp(albedo, FOREST * (1.3 + fine), ledge * steep * (1.0 - smoothstep(TREE_LINE, TREE_LINE + 60.0, height)));
    albedo *= 0.82 + broad * 0.36 + (fine * 0.3 + grit * 0.2) * near;
    float across = abs(place.x - sin(place.z * 0.0017) * 340.0 - sin(place.z * 0.0041) * 110.0);
    float trail = 92.0 + sin(place.z * 0.021) * 9.0 + sin(place.z * 0.057) * 3.0;
    float onTrail = (1.0 - smoothstep(1.8, 3.6, abs(across - trail + grit * 2.0))) * (1.0 - smoothstep(30.0, 45.0, place.y));
    albedo = lerp(albedo, TRAIL * (1.0 + grit), onTrail);
    albedo = pow(albedo, GROUND_DEPTH);
    float snowed = smoothstep(SNOW_LINE - 30.0, SNOW_LINE + 30.0, height) * smoothstep(0.34, 0.74, normal.y + (broad - 0.5) * 0.25 + fine * 0.08);
    albedo = lerp(albedo, SNOW, snowed);
    float foam = 1.0 - smoothstep(0.1, 0.9, place.y + sin(Eye.w * 1.4 + broad * 20.0) * 0.3 + fine * 0.5);
    albedo = lerp(albedo, FOAM, foam * 0.85);

    float2 east = Slope(place.zy * 0.05);
    float2 south = Slope(place.xy * 0.05);
    float3 crag = float3(0.0, east.y, east.x) * weight.x + float3(south.x, south.y, 0.0) * weight.z;
    normal = normalize(normal + crag * (CRAG_HEIGHT * steep));
    float2 bump = (Slope(place.xz * 0.12) + Slope(place.xz * 0.47) * 0.5) * BUMP_HEIGHT * near;
    normal = normalize(normal + float3(bump.x, 0.0, bump.y) * weight.y);
    return albedo;
}

float3 Foliage(float3 tint, float3 place, inout float3 normal, float range) {
    float near = 1.0 / (1.0 + range * BUMP_FADE);
    float leaf = Value(place.xz * 1.6 + place.y * 1.3) + Value(place.zy * 3.1) - 1.0;
    normal = normalize(normal * 0.45 + float3(0.0, 0.75, 0.0));
    return tint * (1.0 + leaf * 0.7 * near);
}

float3 Falls(float3 place, inout float3 normal) {
    float streak = Value(float2(place.z * 0.55, place.y * 0.05 + Eye.w * 1.4)) * 0.6;
    streak += Value(float2(place.z * 1.7, place.y * 0.14 + Eye.w * 3.1)) * 0.4;
    float flat = smoothstep(0.75, 0.95, normal.y);
    normal = normalize(normal * 0.3 + float3(0.0, 0.85, 0.0));
    float3 fall = lerp(FALLS_DEEP, FALLS_WHITE, smoothstep(0.30, 0.72, streak));
    return lerp(fall, FALLS_DEEP * (0.5 + streak * 0.3), flat);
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
    float3 albedo = ToLinear(input.Tint.rgb);
    if (isWater) {
        normal = Ripple(normal, input.World.xz, range);
    } else if (input.Tint.a < FALLS_BELOW) {
        albedo = Falls(input.World, normal);
    } else if (input.Tint.a < FOLIAGE_BELOW) {
        albedo = Foliage(albedo, input.World, normal, range);
    } else if (input.Tint.a < TERRAIN_BELOW) {
        albedo = Ground(input.Tint, input.World, normal, range);
    }

    float3 sun = SunDirection.xyz;
    float3 sunLight = ToLinear(SunColour.rgb) * SUN_INTENSITY * saturate(dot(normal, sun));
    float3 bounce = ToLinear(Horizon.rgb) * GROUND_AMBIENT;
    float3 ambient = lerp(bounce, lerp(ToLinear(Zenith.rgb), ToLinear(Horizon.rgb), 0.3) * SKY_AMBIENT + bounce, 0.5 + 0.5 * normal.y);
    float f0 = isWater ? WATER_F0 : LAND_F0;
    float roughness = isWater ? WATER_ROUGHNESS : LAND_ROUGHNESS;
    float3 gloss = Specular(normal, -ray, sun, roughness, f0) * sunLight;
    float3 colour = albedo * (ambient + sunLight) + gloss;
    if (isWater) {
        float3 mirror = reflect(ray, normal);
        mirror.y = abs(mirror.y);
        float fresnel = Schlick(f0, dot(-ray, normal));
        float3 body = lerp(DEEP_WATER, albedo * (ambient + sunLight), saturate(1.0 - dot(-ray, normal)));
        colour = lerp(body, CloudedSky(mirror), fresnel) + gloss;
    }

    float3 air = SkyColour(normalize(float3(ray.x, max(ray.y, 0.04), ray.z)));
    return float4(ToSrgb(ToneMap(lerp(colour, air, HazeAmount(ray, range)))), 1.0);
}
