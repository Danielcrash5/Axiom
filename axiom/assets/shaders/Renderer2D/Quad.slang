struct VertexInput {
    [[vk::location(0)]] float4 position : POSITION;
    [[vk::location(1)]] float4 color : COLOR0;
};
struct VertexOutput {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : COLOR0;
};
[shader("vertex")]
VertexOutput vertexMain(VertexInput input) {
    VertexOutput output;
    output.position = input.position;
    output.color = input.color;
    return output;
}

[shader("fragment")]
float4 fragmentMain([[vk::location(0)]] float4 color : COLOR0) : SV_Target {
    return color;
}
