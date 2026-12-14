#include "Light.hlsli"
#include "mesh_common.hlsli"

Texture2D MainTex : register(t0);
StructuredBuffer<float3> positions : register(t1);

// positionsでずらしたワールド座標（VSMainとVSShadowで共通）
float4 InstanceToWorld(float3 pos, uint instance_id)
{
    float4 world_pos = mul(World, float4(pos, 1.0f));
    world_pos.xyz += positions[instance_id];
    return world_pos;
}

MeshVSOutput VSMain(VSInput input, uint instance_id : SV_InstanceID)
{
    return MakeMeshOutput(input, InstanceToWorld(input.pos, instance_id), input.normal);
}

float4 PSMain(MeshVSOutput input) : SV_Target
{
    if (light_count == 0)
        return MainTex.Sample(smp, float2(input.uv.x, 1.0f - input.uv.y));

    float3 normal = normalize(input.normal);
    float3 brightness = CalcDiffuseLight(normal, input.worldpos) + HemisphereAmbientLight(normal);
    float4 main_color = MainTex.Sample(smp, input.uv);
    return float4(main_color.rgb * brightness, main_color.a);
}

// 影用。VSMainと同じ位置に置いて深度だけを書く（view_projectionはライトの行列）
// 影のパスも同じマテリアルのpositionsを読むので、影用のマテリアルに別途書き込む必要はない
float4 VSShadow(VSInput input, uint instance_id : SV_InstanceID) : SV_POSITION
{
    return mul(view_projection, InstanceToWorld(input.pos, instance_id));
}
