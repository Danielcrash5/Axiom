struct Transforms { float4x4 viewProjection; float4x4 transform; };
[[vk::binding(0, 0)]] ConstantBuffer<Transforms> transforms;
[[vk::binding(1, 0)]] Texture2D<float4> image;
[[vk::binding(2, 0)]] SamplerState imageSampler;
struct VertexInput {
    [[vk::location(0)]] float4 position : POSITION;
    [[vk::location(1)]] float4 color : COLOR0;
    [[vk::location(2)]] float2 uv : TEXCOORD0;
    [[vk::location(3)]] float textureIndex : TEXCOORD1;
    [[vk::location(4)]] float tilingFactor : TEXCOORD2;
};
struct VertexOutput {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : COLOR0;
    [[vk::location(1)]] float2 uv : TEXCOORD0;
};
[shader("vertex")]
VertexOutput vertexMain(VertexInput input) {
    VertexOutput output;
    output.position = mul(transforms.viewProjection, mul(transforms.transform, input.position));
    output.color = input.color;
    output.uv = input.uv;
    return output;
}
[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target {
    float4 tex = image.Sample(imageSampler, input.uv);
    return float4(tex.bgr, tex.a) * input.color;
}
