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

    float3 normal = normalize(input.normal);
    float3 brightness = CalcDiffuseLight(normal, input.worldpos) + HemisphereAmbientLight(normal);
    return float4(color.rgb * brightness, color.a);
}
