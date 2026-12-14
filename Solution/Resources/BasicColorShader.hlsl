#include "Light.hlsli"
#include "mesh_common.hlsli"

cbuffer Color : register(b0)
{
    float4 color;
}

MeshVSOutput VSMain(VSInput input)
{
    return TransformSkinnedMesh(input);
}

float4 PSMain(MeshVSOutput input) : SV_TARGET
{
    if (light_count == 0)
        return color;

    float3 brightness = CalcDiffuseLight(normalize(input.normal), input.worldpos) + AmbientLight();
    return float4(color.rgb * brightness, color.a);
}
