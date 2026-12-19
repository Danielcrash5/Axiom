import Renderer2DCommon;

struct Transforms { float4x4 viewProjection; float4x4 transform; };
[[vk::binding(0, 0)]] ConstantBuffer<Transforms> transforms;
struct VertexInput {
    [[vk::location(0)]] float3 position : POSITION;
    [[vk::location(1)]] float3 localPosition : TEXCOORD0;
    [[vk::location(2)]] float4 color : COLOR0;
    [[vk::location(3)]] float thickness : TEXCOORD1;
};
struct VertexOutput {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : COLOR0;
    [[vk::location(1)]] float thickness : TEXCOORD0;
    [[vk::location(2)]] float3 localPosition : TEXCOORD1;
};
[shader("vertex")]
VertexOutput vertexMain(VertexInput input) {
    VertexOutput output;
    output.position = transformPosition(transforms.viewProjection, transforms.transform, float4(input.position, 1));
    output.color = input.color;
    output.thickness = input.thickness;
    output.localPosition = input.localPosition;
    return output;
}

struct FragmentInput {
    [[vk::location(0)]] float4 color : COLOR0;
    [[vk::location(1)]] float thickness : TEXCOORD0;
    [[vk::location(2)]] float3 localPosition : TEXCOORD1;
};
[shader("fragment")]
float4 fragmentMain(FragmentInput input) : SV_Target {
    float thickness = clamp(input.thickness, 0.0, 1.0);
    float dist = length(input.localPosition.xy);
    float alpha = 1.0 - smoothstep(0.98, 1.0, dist);
    if (thickness > 0.0) {
        float innerRadius = max(0.0, 1.0 - thickness);
        float innerMask = 1.0 - smoothstep(innerRadius - 0.02, innerRadius + 0.02, dist);
        alpha *= 1.0 - innerMask;
    }
    if (alpha <= 0.001) discard;
    return float4(input.color.rgb, input.color.a * alpha);
}
