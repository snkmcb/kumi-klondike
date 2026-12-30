// One oversized triangle covers the viewport without a vertex buffer.
// SV_VertexID would also read BaseVertex and require shaderDrawParameters.
float4 vertexMain(uint id : SV_VulkanVertexID) : SV_Position
{
    return float4(id == 1 ? 3 : -1, id == 2 ? 3 : -1, 0, 1);
}

struct Felt { float4 color; };
[[vk::push_constant]] ConstantBuffer<Felt> felt;

float linearChannel(float v)
{
    return v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
}

float4 fragmentMain() : SV_Target
{
    float3 rgb = felt.color.rgb;
    return float4(linearChannel(rgb.r), linearChannel(rgb.g), linearChannel(rgb.b), 1);
}
