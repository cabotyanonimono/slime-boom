#include "cabo_pbr.hlsli"
#include "mesh_common.hlsli"

Texture2D albedo_texture : register(t0);
Texture2D normal_texture : register(t1);
TextureCube env_texture : register(t2);

cbuffer Params : register(b0)
{
    float2 tiling;
    float intensity;
    float4 emission_color;
    float emission_intensity;
    float metallic;
    float roughness;
    float env_intensity; // 環境(景色)反射の強さ
    float ambient_influence; // 環境光の影響度 (1 = そのまま, 0 = 環境光なし)
}

struct VSOutput
{
    float4 svpos : SV_POSITION;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float tangent_sign : TANGENT_SIGN;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
    float3 worldpos : TEXCOORD1;
};

VSOutput VSMain(VSInput input)
{
    VSOutput output = (VSOutput)0;

    float4 local_pos = float4(input.pos, 1.0f);
    float3 local_normal = input.normal;
    float3 local_tangent = input.tangent.xyz;
    SkinVertex(input, local_pos, local_normal, local_tangent);

    float4 world_pos = mul(World, local_pos);

    output.svpos = WorldToClip(world_pos);
    output.normal = normalize(mul((float3x3)World, local_normal));
    output.tangent = normalize(mul((float3x3)World, local_tangent));
    output.tangent_sign = input.tangent.w;
    output.color = input.color;
    output.uv = input.uv;
    output.worldpos = world_pos.xyz;
    return output;
}

float4 PSMain(VSOutput input) : SV_TARGET
{
    float2 uv = input.uv * tiling;
    float4 albedo_color = albedo_texture.Sample(smp, uv);
    if (light_count == 0)
        return albedo_color;

    PbrSurface surface;
    surface.albedo = albedo_color.rgb;
    surface.normal = CalcNormalWithNormalMap(normal_texture, uv, input.normal, input.tangent, input.tangent_sign);
    surface.metallic = metallic;
    surface.roughness = roughness;

    float3 view_dir = normalize(camera_pos - input.worldpos);
    float3 fresnel = CalcViewFresnel(surface, view_dir);

    float3 final_color = CalcPbrDirectLight(surface, input.worldpos, view_dir) * intensity;
    final_color += CalcEnvironmentSpecular(env_texture, surface, view_dir, fresnel) * env_intensity;
    final_color += PbrAmbientLight(surface.albedo, fresnel, metallic) * ambient_influence;
    final_color += emission_color.rgb * emission_intensity;

    return float4(final_color, albedo_color.a);
}
