#include "common/surface.hlsli"

cbuffer Draw : register(b0) {
    row_major float4x4 Mvp;
    row_major float4x4 Model;
};

struct VertexInput {
    [[vk::location(0)]] float3 Position : POSITION;
    [[vk::location(2)]] float3 Normal : NORMAL;
    [[vk::location(3)]] float4 Tint : COLOR;
};

float3 WorldNormal(float3 normal) {
    float3x3 model = (float3x3)Model;
    float3x3 cofactor = float3x3(cross(model[1], model[2]), cross(model[2], model[0]), cross(model[0], model[1]));
    return mul(cofactor, normal);
}

Surface VertexMain(VertexInput input) {
    Surface output;
    output.World = mul(Model, float4(input.Position, 1.0)).xyz;
    output.Normal = WorldNormal(input.Normal);
    output.Tint = float4(ToLinear(input.Tint.rgb), input.Tint.a);
    output.Clip = mul(Mvp, float4(input.Position, 1.0));
    return output;
}

float4 PixelMain(Surface input) : SV_Target {
    return float4(ToSrgb(input.Tint.rgb), 1.0);
}
