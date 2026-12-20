struct VertexInput {
    [[vk::location(0)]] float4 position : POSITION;
    [[vk::location(1)]] float4 color : COLOR0;
    [[vk::location(2)]] float2 local : TEXCOORD0;
    [[vk::location(3)]] float thickness : TEXCOORD1;
};

struct VertexOutput {
    float4 position : SV_Position;
    [[vk::location(0)]] float4 color : COLOR0;
    [[vk::location(1)]] float2 local : TEXCOORD0;
    [[vk::location(2)]] float thickness : TEXCOORD1;
};

[shader("vertex")]
VertexOutput vertexMain(VertexInput input) {
    VertexOutput output;
    output.position = input.position;
    output.color = input.color;
    output.local = input.local;
    output.thickness = input.thickness;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target {
    float distance = length(input.local);
    float edge = max(fwidth(distance), 0.0001);
    float alpha = 1.0 - smoothstep(1.0 - edge, 1.0, distance);
    float thickness = saturate(input.thickness);
    if (thickness < 1.0) {
        float inner = 1.0 - thickness;
        alpha *= smoothstep(inner - edge, inner, distance);
    }
    if (alpha <= 0.001) discard;
    return float4(input.color.rgb, input.color.a * alpha);
}
