// Sky, bloom and final grading, all drawn with one full-screen triangle.
struct Post {
    float4x4 inverseViewProj;
    float4 cameraPosition;
    float4 sunDirection;
    float4 params;  // x: bloom threshold, y: time
};

[[vk::binding(0, 0)]] cbuffer PostBuffer { Post post; };
[[vk::binding(1, 0)]] Texture2D<float4> source;
[[vk::binding(2, 0)]] SamplerState linearSampler;
[[vk::binding(3, 0)]] Texture2D<float4> bloom;

struct VertexOut {
    float4 clip : SV_Position;
    [[vk::location(0)]] float2 uv : TEXCOORD0;
};

VertexOut vsMain(uint vertex : SV_VertexID) {
    VertexOut output;
    output.uv = float2((vertex << 1) & 2, vertex & 2);
    output.clip = float4(output.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 1.0, 1.0);
    return output;
}

float hash(float2 p) {
    return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453);
}

float valueNoise(float2 p) {
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(hash(i), hash(i + float2(1, 0)), u.x),
                lerp(hash(i + float2(0, 1)), hash(i + float2(1, 1)), u.x), u.y);
}

float4 fsSky(VertexOut input) : SV_Target {
    float4 far = mul(post.inverseViewProj,
                     float4(input.uv.x * 2.0 - 1.0, 1.0 - input.uv.y * 2.0, 1.0, 1.0));
    float3 ray = normalize(far.xyz / far.w - post.cameraPosition.xyz);
    float3 sun = normalize(post.sunDirection.xyz);
    float horizon = pow(1.0 - saturate(ray.y), 4.0);
    float3 color = lerp(float3(0.08, 0.17, 0.42), float3(0.55, 0.5, 0.6), horizon);
    float towardsSun = saturate(dot(ray, sun));
    color += float3(1.2, 0.5, 0.2) * pow(towardsSun, 6.0) * (0.4 + horizon);
    color += float3(30.0, 18.0, 9.0) * smoothstep(0.9993, 0.9997, towardsSun);
    if (ray.y > 0.02) {
        float2 p = ray.xz / ray.y * 1.6 + post.params.y * 0.01;
        float density = valueNoise(p) * 0.55 + valueNoise(p * 2.7) * 0.3 + valueNoise(p * 6.3) * 0.15;
        float cover = smoothstep(0.5, 0.8, density) * saturate(ray.y * 6.0);
        float3 cloud = lerp(float3(0.5, 0.42, 0.5), float3(1.5, 0.85, 0.55), pow(towardsSun, 3.0));
        color = lerp(color, cloud, cover * 0.8);
    }
    return float4(color, 1.0);
}

float3 tap(float2 uv) {
    return source.SampleLevel(linearSampler, uv, 0.0).rgb;
}

float2 texelSize() {
    float2 size;
    source.GetDimensions(size.x, size.y);
    return 1.0 / size;
}

float4 fsDown(VertexOut input) : SV_Target {
    float2 t = texelSize();
    float3 color = tap(input.uv + t * float2(-1, -1)) + tap(input.uv + t * float2(1, -1))
                   + tap(input.uv + t * float2(-1, 1)) + tap(input.uv + t * float2(1, 1));
    color *= 0.25;
    float brightness = max(color.r, max(color.g, color.b));
    float keep = post.params.x > 0.0 ? saturate((brightness - post.params.x) / max(brightness, 0.001)) : 1.0;
    return float4(color * keep, 1.0);
}

float4 fsUp(VertexOut input) : SV_Target {
    float2 t = texelSize();
    float3 color = tap(input.uv) * 4.0;
    color += (tap(input.uv + float2(t.x, 0)) + tap(input.uv - float2(t.x, 0))
              + tap(input.uv + float2(0, t.y)) + tap(input.uv - float2(0, t.y))) * 2.0;
    color += tap(input.uv + t) + tap(input.uv - t) + tap(input.uv + float2(t.x, -t.y))
             + tap(input.uv + float2(-t.x, t.y));
    return float4(color / 16.0, 1.0);
}

float4 fsComposite(VertexOut input) : SV_Target {
    float3 color = tap(input.uv) + bloom.SampleLevel(linearSampler, input.uv, 0.0).rgb * 0.12;
    color *= 0.85;
    color = saturate((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14));
    float luminance = dot(color, float3(0.2126, 0.7152, 0.0722));
    color = saturate(lerp(float3(luminance, luminance, luminance), color, 1.12));
    float2 edge = input.uv - 0.5;
    color *= 1.0 - dot(edge, edge) * 0.45;
    color = pow(color, 1.0 / 2.2) + (hash(input.clip.xy) - 0.5) / 255.0;
    return float4(color, 1.0);
}
