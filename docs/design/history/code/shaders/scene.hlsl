// Terrain, instanced props and their shadow pass.
struct Frame {
    float4x4 viewProj;
    float4x4 lightViewProj;
    float4 sunDirection;   // xyz: towards the sun
    float4 cameraPosition;
    float4 params;         // x: time, y: shadow map texel count
};

[[vk::binding(0, 0)]] cbuffer FrameBuffer { Frame frame; };
[[vk::binding(1, 0)]] Texture2D<float> shadowMap;

struct VertexIn {
    [[vk::location(0)]] float3 position : POSITION;
    [[vk::location(1)]] float3 normal : NORMAL;
    [[vk::location(2)]] float4 offsetScale : TEXCOORD0; // per instance
};

struct VertexOut {
    float4 clip : SV_Position;
    [[vk::location(0)]] float3 world : TEXCOORD0;
    [[vk::location(1)]] float3 normal : TEXCOORD1;
    [[vk::location(2)]] float isProp : TEXCOORD2;
};

float3 worldPosition(VertexIn input) {
    return input.position * input.offsetScale.w + input.offsetScale.xyz;
}

VertexOut vsMain(VertexIn input) {
    VertexOut output;
    output.world = worldPosition(input);
    output.clip = mul(frame.viewProj, float4(output.world, 1.0));
    output.normal = input.normal;
    output.isProp = input.offsetScale.w > 1.001 ? 1.0 : 0.0;
    return output;
}

// Physics balls: same instancing, their own material.
VertexOut vsBall(VertexIn input) {
    VertexOut output = vsMain(input);
    output.isProp = 2.0;
    return output;
}

float4 vsShadow(VertexIn input) : SV_Position {
    return mul(frame.lightViewProj, float4(worldPosition(input), 1.0));
}

// The shadow pass writes depth into a colour target, so no comparison sampler is needed.
float4 fsShadow(float4 clip : SV_Position) : SV_Target {
    return float4(clip.z, 0.0, 0.0, 1.0);
}

float hash(float2 p) {
    return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453);
}

float valueNoise(float2 p) {
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(hash(i), hash(i + float2(1, 0)), u.x),
                lerp(hash(i + float2(0, 1)), hash(i + float2(1, 1)), u.x), u.y);
}

float shadowFactor(float3 world, float3 normal) {
    float4 clip = mul(frame.lightViewProj, float4(world + normal * 0.6, 1.0));
    float2 uv = clip.xy * float2(0.5, -0.5) + 0.5;
    if (any(uv < 0.0) || any(uv > 1.0)) {
        return 1.0;
    }
    int2 texel = int2(uv * frame.params.y);
    float lit = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            float depth = shadowMap.Load(int3(texel + int2(x, y), 0)).r;
            lit += clip.z - 0.0015 <= depth ? 1.0 : 0.0;
        }
    }
    return lit / 9.0;
}

float distributionGgx(float nDotH, float roughness) {
    float a2 = pow(roughness, 4.0);
    float d = nDotH * nDotH * (a2 - 1.0) + 1.0;
    return a2 / (3.14159265 * d * d);
}

float geometrySmith(float nDotV, float nDotL, float roughness) {
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    return (nDotV / (nDotV * (1.0 - k) + k)) * (nDotL / (nDotL * (1.0 - k) + k));
}

float4 fsMain(VertexOut input) : SV_Target {
    float3 n = normalize(input.normal);
    float detail = valueNoise(input.world.xz * 0.7) * 0.6 + valueNoise(input.world.xz * 3.1) * 0.4;
    // Fine bumps without extra triangles, faded out with distance to avoid shimmer.
    float2 p = input.world.xz * 2.3;
    float base = valueNoise(p);
    float bump = saturate(1.0 - length(frame.cameraPosition.xyz - input.world) / 140.0) * 0.5;
    n = normalize(n - float3(valueNoise(p + float2(0.25, 0)) - base, 0, valueNoise(p + float2(0, 0.25)) - base) * bump * 4.0);

    // Procedural material: grass, rock on slopes, snow up high.
    float3 albedo = lerp(float3(0.05, 0.12, 0.03), float3(0.16, 0.22, 0.05), detail);
    float roughness = 0.85;
    float rock = saturate((0.82 - n.y) * 6.0 + (detail - 0.5));
    albedo = lerp(albedo, lerp(float3(0.14, 0.11, 0.09), float3(0.27, 0.23, 0.2), detail), rock);
    float snow = saturate((input.world.y - 34.0 + detail * 8.0) * 0.18) * saturate((n.y - 0.55) * 4.0);
    albedo = lerp(albedo, float3(0.8, 0.83, 0.9), snow);
    roughness = lerp(roughness, 0.45, snow);
    if (input.isProp > 1.5) {
        albedo = float3(0.75, 0.12, 0.02);
        roughness = 0.3;
    } else if (input.isProp > 0.5) {
        albedo = lerp(float3(0.02, 0.09, 0.04), float3(0.07, 0.19, 0.07), detail);
        roughness = 0.7;
    }

    float3 l = normalize(frame.sunDirection.xyz);
    float3 v = normalize(frame.cameraPosition.xyz - input.world);
    float3 h = normalize(l + v);
    float nDotL = saturate(dot(n, l));
    float nDotV = max(dot(n, v), 0.001);
    float3 fresnel = 0.04 + 0.96 * pow(1.0 - saturate(dot(h, v)), 5.0);
    float3 specular = distributionGgx(saturate(dot(n, h)), roughness) * geometrySmith(nDotV, nDotL, roughness)
                      * fresnel / max(4.0 * nDotV * nDotL, 0.001);

    float3 sun = float3(1.0, 0.72, 0.45) * 5.0;
    float visibility = nDotL > 0.0 ? shadowFactor(input.world, n) : 0.0;
    float3 direct = ((1.0 - fresnel) * albedo / 3.14159265 + specular) * sun * nDotL * visibility;
    float3 sky = lerp(float3(0.16, 0.12, 0.1), float3(0.25, 0.4, 0.75), n.y * 0.5 + 0.5);
    float3 color = direct + albedo * sky * 0.7;

    // Height fog with a warm glow towards the sun.
    float distanceToCamera = length(frame.cameraPosition.xyz - input.world);
    float fog = 1.0 - exp(-distanceToCamera * 0.0022 * exp(-max(input.world.y, 0.0) * 0.04));
    float3 fogColor = lerp(float3(0.32, 0.42, 0.62), float3(1.1, 0.55, 0.28), pow(saturate(dot(-v, l)), 4.0));
    return float4(lerp(color, fogColor, fog), 1.0);
}
