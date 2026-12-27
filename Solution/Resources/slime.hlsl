#define SLIME_TYPE_PARAMS_REGISTER t5
#include "cabo_pbr.hlsli"
#include "dithering.hlsli"
#include "mesh_common.hlsli"
#include "slime.hlsli"

cbuffer DamageColor : register(b0)
{
    float4 damage_color;
}

cbuffer PlayerPos : register(b1)
{
    float3 player_pos;
}

cbuffer DitheringRadius : register(b2)
{
    float dithering_radius;
}

cbuffer Intensity : register(b3)
{
    float intensity;
    float metallic;
    float roughness;
    float env_intensity; // 環境(景色)反射の強さ
    float ambient_influence; // 環境光の影響度 (1 = そのまま, 0 = 環境光なし)
}

StructuredBuffer<SlimeData> slimes : register(t0);
Texture2D base_texture : register(t1);
Texture2D speed_texture : register(t2);
Texture2D tank_texture : register(t3);
TextureCube env_texture : register(t4);

// 種類の表の texture_index で、使うテクスチャを選ぶ。テクスチャを足すときはここに追加する。
float4 SampleSlimeTexture(uint texture_index, float2 uv)
{
    if (texture_index == 1)
        return speed_texture.Sample(smp, uv);
    if (texture_index == 2)
        return tank_texture.Sample(smp, uv);
    return base_texture.Sample(smp, uv);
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
    uint instance_id : Instance_ID;
};

// スライムの頂点をワールド座標に変換する（VSMainとVSShadowで共通）
// rot: 進行方向への回転（法線の変換に使う）
// 大きさや揺れ幅を変えたら、カリング用の球(slime_bounds.compute)からはみ出さないか確かめること
// 動かし方を変えたら slime_motion_vectors.hlsl の SlimeLocalToWorld も同じように変えること
float4 SlimeToWorld(float3 pos, uint instance_id, out float3x3 rot)
{
    SlimeData slime = slimes[instance_id];

    float3 local_pos = mul(EulerToRotationMatrix(slime.rotation), pos);
    local_pos *= GetSlimeTypeParams(slime.slime_type).size_scale;

    // ぷるぷる揺らす。instance_idで揺れのタイミングをずらす
    local_pos.z += sin(time.x * 5.0f + local_pos.y * 0.03f + instance_id) * SLIME_SWAY_AMPLITUDE;
    local_pos.y += sin(time.x * 5.0f + local_pos.z * 0.03f + instance_id) * SLIME_SWAY_AMPLITUDE;

    // 進行方向を向かせる
    rot = LookRotation(normalize(float3(slime.velocity.x, 0.0f, slime.velocity.z)), float3(0, 1, 0));
    local_pos = mul(rot, local_pos);

    float4 world_pos = mul(World, float4(local_pos, 1.0f));
    world_pos.xyz += slime.position;
    return world_pos;
}

VSOutput VSMain(VSInput input, uint instance_id : SV_InstanceID)
{
    VSOutput output = (VSOutput)0;
    instance_id = ResolveInstanceId(instance_id);

    float3x3 rot;
    float4 world_pos = SlimeToWorld(input.pos, instance_id, rot);

    output.svpos = WorldToClip(world_pos);
    output.normal = normalize(mul((float3x3)World, mul(rot, input.normal)));
    output.tangent = normalize(mul((float3x3)World, input.tangent.xyz));
    output.tangent_sign = input.tangent.w;
    output.color = input.color;
    output.uv = input.uv;
    output.worldpos = world_pos.xyz;
    output.instance_id = instance_id;
    return output;
}

// ダメージを受けた直後は damage_color、それ以外は種類ごとのテクスチャと色
float4 CalcSlimeAlbedo(uint instance_id, float2 uv)
{
    if (slimes[instance_id].damage_color_timer > 0.0f)
        return damage_color;

    SlimeTypeParams type_params = GetSlimeTypeParams(slimes[instance_id].slime_type);
    return SampleSlimeTexture(type_params.texture_index, uv) * type_params.albedo_tint;
}

float4 PSMain(VSOutput input) : SV_Target
{
    Dithering(input.svpos.xy, input.worldpos, camera_pos, player_pos, dithering_radius);

    float4 albedo_color = CalcSlimeAlbedo(input.instance_id, input.uv);

    PbrSurface surface;
    surface.albedo = albedo_color.rgb;
    surface.normal = normalize(input.normal);
    surface.metallic = metallic;
    surface.roughness = roughness;

    float3 view_dir = normalize(camera_pos - input.worldpos);
    float3 fresnel = CalcViewFresnel(surface, view_dir);

    float3 final_color = CalcPbrDirectLight(surface, input.worldpos, view_dir) * intensity;
    final_color += CalcEnvironmentSpecular(env_texture, surface, view_dir, fresnel) * env_intensity;
    final_color += CalcPbrAmbientLight(surface, view_dir) * ambient_influence;
    return float4(final_color, albedo_color.a);
}

// 影用。VSMainと同じ位置に変形して深度だけを書く（view_projectionはライトの行列）
float4 VSShadow(VSInput input, uint instance_id : SV_InstanceID) : SV_POSITION
{
    instance_id = ResolveInstanceId(instance_id);

    float3x3 rot;
    float4 world_pos = SlimeToWorld(input.pos, instance_id, rot);
    return mul(view_projection, world_pos);
}
