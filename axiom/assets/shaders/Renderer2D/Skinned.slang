import Renderer2DCommon;

struct Transforms {
    float4x4 viewProjection;
    float4x4 transform;
    float4x4 bones[64];
};
[[vk::binding(0, 0)]] ConstantBuffer<Transforms> transforms;
struct VertexInput {
    [[vk::location(0)]] float3 position : POSITION;
    [[vk::location(1)]] float4 color : COLOR0;
    [[vk::location(2)]] float2 uv : TEXCOORD0;
    [[vk::location(3)]] float4 boneIndices : TEXCOORD1;
    [[vk::location(4)]] float4 boneWeights : TEXCOORD2;
};
struct VertexOutput {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : COLOR0;
    [[vk::location(1)]] float2 uv : TEXCOORD0;
};
[shader("vertex")]
VertexOutput vertexMain(VertexInput input) {
    float4x4 skin =
        transforms.bones[int(input.boneIndices.x)] * input.boneWeights.x +
        transforms.bones[int(input.boneIndices.y)] * input.boneWeights.y +
        transforms.bones[int(input.boneIndices.z)] * input.boneWeights.z +
        transforms.bones[int(input.boneIndices.w)] * input.boneWeights.w;
    VertexOutput output;
    output.position = transformPosition(transforms.viewProjection, transforms.transform, mul(skin, float4(input.position, 1)));
    output.color = input.color;
    output.uv = input.uv;
    return output;
}

[[vk::binding(0, 0)]] Texture2D<float4> image;
[[vk::binding(1, 0)]] SamplerState imageSampler;
struct FragmentInput {
    [[vk::location(0)]] float4 color : COLOR0;
    [[vk::location(1)]] float2 uv : TEXCOORD0;
};
[shader("fragment")]
float4 fragmentMain(FragmentInput input) : SV_Target {
    return image.Sample(imageSampler, input.uv) * input.color;
}
