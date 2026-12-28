// Fireflies simulated by a compute shader and drawn as additive billboards.
struct Particle {
    float4 positionLife;
    float4 velocitySeed;
};

struct Frame {
    float4x4 viewProj;
    float4 cameraRight;
    float4 cameraUp;
    float4 center;  // xyz: spawn centre, w: time
    float4 step;    // x: delta seconds
};

[[vk::binding(0, 0)]] cbuffer FrameBuffer { Frame frame; };
[[vk::binding(1, 0)]] RWStructuredBuffer<Particle> particles;
[[vk::binding(2, 0)]] StructuredBuffer<Particle> readParticles;

float hash(float n) {
    return frac(sin(n) * 43758.5453);
}

[numthreads(64, 1, 1)]
void csMain(uint3 id : SV_DispatchThreadID) {
    uint count;
    uint stride;
    particles.GetDimensions(count, stride);
    if (id.x >= count) {
        return;
    }
    Particle p = particles[id.x];
    float seed = p.velocitySeed.w;
    float t = frame.center.w;
    p.positionLife.w -= frame.step.x;
    if (p.positionLife.w <= 0.0) {
        float r = sqrt(hash(seed + t)) * 140.0;
        float a = hash(seed * 1.7 + t) * 6.2831853;
        p.positionLife = float4(frame.center.x + cos(a) * r, frame.center.y + hash(seed * 2.3 + t) * 30.0,
                                frame.center.z + sin(a) * r, 2.0 + hash(seed * 3.1 + t) * 6.0);
        p.velocitySeed.xyz = float3(0.0, 0.0, 0.0);
    }
    float3 q = p.positionLife.xyz * 0.08;
    float3 swirl = float3(sin(q.z + t * 0.7), sin(q.x + t * 0.5) * 0.4 + 0.15, cos(q.y + q.x + t * 0.6));
    p.velocitySeed.xyz = lerp(p.velocitySeed.xyz, swirl * 3.0, saturate(frame.step.x * 2.0));
    p.positionLife.xyz += p.velocitySeed.xyz * frame.step.x;
    particles[id.x] = p;
}

struct VertexOut {
    float4 clip : SV_Position;
    [[vk::location(0)]] float2 uv : TEXCOORD0;
    [[vk::location(1)]] float glow : TEXCOORD1;
};

VertexOut vsMain(uint vertex : SV_VertexID, uint instance : SV_InstanceID) {
    static const float2 corners[6] = { float2(-1, -1), float2(1, -1), float2(1, 1),
                                       float2(-1, -1), float2(1, 1), float2(-1, 1) };
    Particle p = readParticles[instance];
    float2 corner = corners[vertex];
    float3 world = p.positionLife.xyz
                   + (frame.cameraRight.xyz * corner.x + frame.cameraUp.xyz * corner.y) * 0.07;
    VertexOut output;
    output.clip = mul(frame.viewProj, float4(world, 1.0));
    output.uv = corner;
    // clip.w is the distance in front of the camera: fade out before a particle fills the screen.
    output.glow = saturate(p.positionLife.w) * saturate((output.clip.w - 8.0) / 25.0);
    return output;
}

float4 fsMain(VertexOut input) : SV_Target {
    float falloff = saturate(1.0 - dot(input.uv, input.uv));
    return float4(float3(2.2, 1.3, 0.35) * falloff * falloff * input.glow, 0.0);
}
