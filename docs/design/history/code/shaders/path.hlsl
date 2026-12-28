// Software ray tracer and path tracer: rays against the terrain heightfield and five spheres.
// Browsers expose no ray-tracing hardware, so every intersection is plain compute.
struct Trace {
    float4x4 inverseViewProj;
    float4 cameraPosition; // w: 1 path tracing, 0 real-time ray tracing
    float4 sunDirection;
    float4 params; // x width, y height, z samples so far, w field half-width
};

[[vk::binding(0, 0)]] cbuffer TraceBuffer { Trace trace; };
[[vk::binding(1, 0)]] RWStructuredBuffer<float4> accumulation;
[[vk::binding(2, 0)]] Texture2D<float> field;
[[vk::binding(3, 0)]] StructuredBuffer<float4> image;

static const float PI = 3.14159265;
static const int DIFFUSE = 0;
static const int METAL = 1;
static const int GLASS = 2;
static const int LIGHT = 3;

struct Hit {
    float t;
    float3 position;
    float3 normal;
    float3 albedo;
    int material;
    float roughness;
};

uint pcg(inout uint state) {
    state = state * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}
float random(inout uint state) { return float(pcg(state)) / 4294967295.0; }

float terrainHeight(float2 p) {
    float2 uv = clamp((p / trace.params.w) * 0.5 + 0.5, 0.0, 1.0) * 1023.0;
    int2 i = min(int2(uv), int2(1022, 1022));
    float2 f = uv - float2(i);
    float a = field.Load(int3(i, 0)).r;
    float b = field.Load(int3(i + int2(1, 0), 0)).r;
    float c = field.Load(int3(i + int2(0, 1), 0)).r;
    float d = field.Load(int3(i + int2(1, 1), 0)).r;
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

// Steps are proportional to the height above ground, then the crossing is bisected.
float marchTerrain(float3 origin, float3 direction, int steps, float relax) {
    float t = 0.05;
    float previous = 0.0;
    for (int i = 0; i < steps; ++i) {
        float3 p = origin + direction * t;
        if (any(abs(p.xz) > trace.params.w) || (p.y > 100.0 && direction.y > 0.0)) {
            break;
        }
        float above = p.y - terrainHeight(p.xz);
        if (above < 0.0) {
            float low = previous, high = t;
            for (int j = 0; j < 7; ++j) {
                float middle = (low + high) * 0.5;
                float3 q = origin + direction * middle;
                if (q.y < terrainHeight(q.xz)) high = middle; else low = middle;
            }
            return high;
        }
        previous = t;
        t += max(0.12 + t * 0.004, above * relax);
    }
    return -1.0;
}

void sphere(float3 origin, float3 direction, float2 at, float radius, int material, float3 albedo,
            float roughness, inout Hit hit) {
    float3 center = float3(at.x, terrainHeight(at) + radius, at.y);
    float3 oc = origin - center;
    float b = dot(oc, direction);
    float h = b * b - dot(oc, oc) + radius * radius;
    if (h < 0.0) return;
    float t = -b - sqrt(h);
    if (t < 0.01) t = -b + sqrt(h);
    if (t < 0.01 || t >= hit.t) return;
    hit.t = t;
    hit.position = origin + direction * t;
    hit.normal = (hit.position - center) / radius;
    hit.material = material;
    hit.albedo = albedo;
    hit.roughness = roughness;
}

bool intersect(float3 origin, float3 direction, out Hit hit) {
    hit.t = 1.0e9;
    hit.position = 0.0;
    hit.normal = float3(0, 1, 0);
    hit.albedo = 0.0;
    hit.material = DIFFUSE;
    hit.roughness = 1.0;
    sphere(origin, direction, float2(0, 0), 7.0, METAL, float3(0.95, 0.96, 0.97), 0.0, hit);
    sphere(origin, direction, float2(15, 7), 5.0, GLASS, float3(0.96, 0.99, 0.98), 0.0, hit);
    sphere(origin, direction, float2(-12, 11), 4.0, METAL, float3(1.0, 0.72, 0.3), 0.18, hit);
    sphere(origin, direction, float2(6, -15), 4.5, DIFFUSE, float3(0.6, 0.05, 0.04), 1.0, hit);
    sphere(origin, direction, float2(9, 18), 2.0, LIGHT, float3(9.0, 4.0, 1.2), 1.0, hit);
    float t = marchTerrain(origin, direction, 320, 0.35);
    if (t > 0.0 && t < hit.t) {
        hit.t = t;
        hit.position = origin + direction * t;
        float2 p = hit.position.xz;
        float e = 0.6;
        hit.normal = normalize(float3(terrainHeight(p - float2(e, 0)) - terrainHeight(p + float2(e, 0)), 2.0 * e,
                                      terrainHeight(p - float2(0, e)) - terrainHeight(p + float2(0, e))));
        // shortcut: simpler than the raster material; share one include if they must match.
        float rock = saturate((0.82 - hit.normal.y) * 6.0);
        hit.albedo = lerp(float3(0.1, 0.17, 0.04), float3(0.22, 0.18, 0.15), rock);
        hit.albedo = lerp(hit.albedo, float3(0.8, 0.83, 0.9), saturate((hit.position.y - 34.0) * 0.18));
        hit.material = DIFFUSE;
    }
    return hit.t < 1.0e9;
}

float3 sky(float3 direction) {
    float3 sun = normalize(trace.sunDirection.xyz);
    float up = saturate(direction.y);
    float3 color = lerp(float3(0.7, 0.42, 0.3), float3(0.12, 0.24, 0.55), pow(up, 0.45));
    color += float3(1.0, 0.5, 0.2) * pow(saturate(dot(direction, sun)), 8.0);
    return color;
}

float3 cosineDirection(float3 n, inout uint state) {
    float a = random(state) * 2.0 * PI;
    float z = random(state) * 2.0 - 1.0;
    float r = sqrt(1.0 - z * z);
    return normalize(n + float3(r * cos(a), r * sin(a), z) + n * 1.0e-4);
}

float3 radiance(float3 origin, float3 direction, inout uint state) {
    float3 sun = normalize(trace.sunDirection.xyz);
    float3 color = 0.0;
    float3 throughput = 1.0;
    for (int bounce = 0; bounce < 5; ++bounce) {
        Hit hit;
        if (!intersect(origin, direction, hit)) {
            color += throughput * sky(direction);
            break;
        }
        if (hit.material == LIGHT) {
            color += throughput * hit.albedo;
            break;
        }
        float3 n = dot(hit.normal, direction) < 0.0 ? hit.normal : -hit.normal;
        bool noisy = trace.cameraPosition.w > 0.5; // path tracing picks bounces at random
        if (hit.material == GLASS) {
            bool entering = dot(hit.normal, direction) < 0.0;
            float eta = entering ? 1.0 / 1.5 : 1.5;
            float cosine = saturate(-dot(direction, n));
            float fresnel = 0.04 + 0.96 * pow(1.0 - cosine, 5.0);
            float3 bent = refract(direction, n, eta);
            bool mirrored = dot(bent, bent) < 0.5 || (noisy && random(state) < fresnel);
            direction = mirrored ? reflect(direction, n) : normalize(bent);
            origin = hit.position + direction * 0.02;
            throughput *= hit.albedo;
            continue;
        }
        origin = hit.position + n * 0.04;
        if (hit.material == METAL) {
            direction = normalize(reflect(direction, n) + cosineDirection(n, state) * (noisy ? hit.roughness : 0.0));
            throughput *= hit.albedo;
            continue;
        }
        // Diffuse: sample the sun directly (with a soft-edged disc), then bounce.
        float3 toSun = normalize(sun + float3(random(state) - 0.5, random(state) - 0.5, random(state) - 0.5) * (noisy ? 0.04 : 0.0));
        float facing = dot(n, toSun);
        if (facing > 0.0) {
            Hit blocker;
            if (!intersect(origin, toSun, blocker)) {
                color += throughput * hit.albedo / PI * float3(1.0, 0.72, 0.45) * 5.0 * facing;
            }
        }
        if (!noisy) {
            // Ray tracing stops here: flat sky light stands in for further bounces.
            color += throughput * hit.albedo * lerp(float3(0.1, 0.09, 0.08), float3(0.2, 0.28, 0.45), n.y * 0.5 + 0.5);
            break;
        }
        throughput *= hit.albedo;
        direction = cosineDirection(n, state);
    }
    return min(color, 20.0); // clamps rare very bright samples
}

[numthreads(8, 8, 1)]
void csMain(uint3 id : SV_DispatchThreadID) {
    uint width = uint(trace.params.x);
    if (id.x >= width || id.y >= uint(trace.params.y)) return;
    uint index = id.y * width + id.x;
    uint samples = uint(trace.params.z);
    uint state = index * 1973u + samples * 9277u + 1u;
    pcg(state);
    float2 jitter = trace.cameraPosition.w > 0.5 ? float2(random(state), random(state)) : float2(0.5, 0.5);
    float2 ndc = (float2(id.xy) + jitter) / trace.params.xy * float2(2, -2) + float2(-1, 1);
    float4 far = mul(trace.inverseViewProj, float4(ndc, 1.0, 1.0));
    float3 origin = trace.cameraPosition.xyz;
    float3 result = radiance(origin, normalize(far.xyz / far.w - origin), state);
    float3 previous = samples == 0u ? float3(0, 0, 0) : accumulation[index].rgb;
    accumulation[index] = float4(lerp(previous, result, 1.0 / float(samples + 1u)), 1.0);
}

float4 vsMain(uint id : SV_VertexID) : SV_Position {
    return float4(float2((id << 1) & 2, id & 2) * 2.0 - 1.0, 0.0, 1.0);
}

float4 fsMain(float4 position : SV_Position) : SV_Target {
    float scale = trace.sunDirection.w; // traced width / surface width
    uint width = uint(trace.params.x), height = uint(trace.params.y);
    float2 ndcPixel = position.xy * scale;
    uint x = min(uint(ndcPixel.x), width - 1u);
    uint y = min(uint(ndcPixel.y), height - 1u);
    float3 c = image[y * width + x].rgb * 0.85;
    c = saturate((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14)); // ACES
    return float4(pow(c, 1.0 / 2.2), 1.0);
}
