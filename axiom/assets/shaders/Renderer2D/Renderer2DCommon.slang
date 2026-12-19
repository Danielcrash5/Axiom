module Renderer2DCommon;

public float4 transformPosition(float4x4 viewProjection, float4 position) {
    return mul(viewProjection, position);
}

public float4 transformPosition(float4x4 viewProjection, float4x4 transform, float4 position) {
    return mul(viewProjection, mul(transform, position));
}
