import Renderer2DCommon;

struct Transforms { float4x4 viewProjection; };
[[vk::binding(0, 0)]] ConstantBuffer<Transforms> transforms;
struct VertexInput {
    [[vk::location(0)]] float3 position : POSITION;
    [[vk::location(1)]] float4 color : COLOR0;
};
struct VertexOutput {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : COLOR0;
};
[shader("vertex")]
VertexOutput vertexMain(VertexInput input) {
    VertexOutput output;
    output.position = transformPosition(transforms.viewProjection, float4(input.position, 1));
    output.color = input.color;
    return output;
}

[shader("fragment")]
float4 fragmentMain([[vk::location(0)]] float4 color : COLOR0) : SV_Target {
    return color;
}
