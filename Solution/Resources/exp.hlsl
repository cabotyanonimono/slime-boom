#include "cabo_pbr.hlsli"
#include "exp.hlsli"
#include "mesh_common.hlsli"

Texture2D MainTex : register(t0);
StructuredBuffer<Exp> exps : register(t1);

// 非アクティブな経験値を飛ばす、画面外の位置
static const float4 OFFSCREEN_POSITION = float4(-100000000.0f, 0.0f, 0.0f, 0.0f);

// 経験値の頂点をワールド座標に変換する（VSMainとVSShadowで共通）
float4 ExpToWorld(float3 pos, uint instance_id)
{
    return mul(World, float4(pos + exps[instance_id].pos, 1.0f));
}

MeshVSOutput VSMain(VSInput input, uint instance_id : SV_InstanceID)
{
    if (exps[instance_id].is_active == false)
    {
        MeshVSOutput output = (MeshVSOutput)0;
        output.svpos = OFFSCREEN_POSITION;
        return output;
    }
    return MakeMeshOutput(input, ExpToWorld(input.pos, instance_id), input.normal);
}

float4 PSMain(MeshVSOutput input) : SV_Target
{
    if (light_count == 0)
        return MainTex.Sample(smp, float2(input.uv.x, 1.0f - input.uv.y));

    float3 normal = normalize(input.normal);
    float3 brightness = CalcDiffuseLight(normal, input.worldpos);
    float4 albedo_color = MainTex.Sample(smp, input.uv);

    float3 lighting_color = float3(0.0f, 0.0f, 0.0f);
    for (uint i = 0; i < light_count; ++i)
    {
        float3 light_dir;
        if (GetLight(i).type == LIGHT_TYPE_DIRECTIONAL)
            light_dir = normalize(-GetLight(i).direction);
        else
            light_dir = normalize(GetLight(i).pos - input.worldpos);
        lighting_color += CalcLighting(albedo_color.rgb, 0.0f, 0.0f, normal, light_dir, camera_dir);
    }

    brightness += 2.0f;
    return float4(lighting_color * brightness + albedo_color.rgb * AmbientLight(), albedo_color.a);
}

// 影用。VSMainと同じ位置に置いて深度だけを書く（view_projectionはライトの行列）
float4 VSShadow(VSInput input, uint instance_id : SV_InstanceID) : SV_POSITION
{
    // 非アクティブな経験値は影も落とさない
    if (exps[instance_id].is_active == false)
        return OFFSCREEN_POSITION;

    return mul(view_projection, ExpToWorld(input.pos, instance_id));
}
