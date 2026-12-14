#include "Light.hlsli"
#include "mesh_common.hlsli"

Texture2D _MainTex : register(t0);

MeshVSOutput VSMain(VSInput input)
{
    return TransformSkinnedMesh(input);
}

float4 PSMain(MeshVSOutput input) : SV_TARGET
{
    if (light_count == 0)
        return _MainTex.Sample(smp, float2(input.uv.x, 1.0f - input.uv.y));

    float3 brightness = CalcDiffuseLight(normalize(input.normal), input.worldpos) + AmbientLight();
    float4 main_color = _MainTex.Sample(smp, input.uv);
    return float4(main_color.rgb * brightness, main_color.a);
}
