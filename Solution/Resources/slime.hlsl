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
// 動かし方を変えたら slime_motion_vectors.hlsl の SlimeLocalToWorld も同じように変えること
float4 SlimeToWorld(float3 pos, uint instance_id, out float3x3 rot)
{
    SlimeData slime = slimes[instance_id];

    float3 local_pos = mul(EulerToRotationMatrix(slime.rotation), pos);
    local_pos *= GetSlimeTypeParams(slime.slime_type).size_scale;

    // ぷるぷる揺らす。instance_idで揺れのタイミングをずらす
    local_pos.z += sin(time.x * 5.0f + local_pos.y * 0.03f + instance_id) * 5.15f;
    local_pos.y += sin(time.x * 5.0f + local_pos.z * 0.03f + instance_id) * 5.15f;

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

// ---- ゼリーの質感 ----
static const float SCATTER_WRAP = 0.6f;           // 光が影側へ回り込む量
static const float SCATTER_STRENGTH = 0.12f;      // 回り込んだ光の強さ
static const float BACKLIGHT_STRENGTH = 0.35f;    // 逆光で透ける光の強さ
static const float RIM_POWER = 2.5f;              // 大きいほど縁の光が細くなる
static const float RIM_STRENGTH = 1.6f;           // 縁の光の強さ
static const float SCATTER_SHADOW_OFFSET = 1.5f;  // 自分の影を避けるために、影を調べる位置を光の方向へずらす距離

// 体の中を通ってきた光。影側に回り込む光と、逆光で透ける光の合計
float3 CalcSlimeScatter(float3 albedo, float3 normal, float3 world_pos, float3 view_dir, float size_scale)
{
    const int cascade_index = CalcCascadeIndex(world_pos);

    float3 scatter = float3(0.0f, 0.0f, 0.0f);
    for (uint i = 0; i < light_count; ++i)
    {
        Light light = GetLight(i);
        float3 to_light = light.type == LIGHT_TYPE_DIRECTIONAL ? -light.direction : light.pos - world_pos;
        float shadow_offset = SCATTER_SHADOW_OFFSET * size_scale;
        // スポットライトを通り越すと光の向きが逆になるので、ライトの手前までに抑える
        if (light.type != LIGHT_TYPE_DIRECTIONAL)
            shadow_offset = min(shadow_offset, length(to_light) * 0.5f);
        float3 shadow_pos = world_pos + normalize(to_light) * shadow_offset;

        float3 light_dir;
        float3 radiance = CalcLightRadiance(light, shadow_pos, cascade_index, light_dir);

        float n_dot_l = dot(normal, light_dir);
        float wrapped = saturate((n_dot_l + SCATTER_WRAP) / (1.0f + SCATTER_WRAP)) - saturate(n_dot_l);
        float backlight = pow(saturate(dot(view_dir, -light_dir)), 4.0f);
        scatter += radiance * (max(wrapped, 0.0f) * SCATTER_STRENGTH + backlight * BACKLIGHT_STRENGTH);
    }
    return albedo * scatter;
}

// 縁ほど明るくする光。体の色を残したまま、周りの明るさに合わせて光らせる
float3 CalcSlimeRim(float3 albedo, float3 normal, float3 view_dir)
{
    float rim = pow(1.0f - saturate(dot(normal, view_dir)), RIM_POWER);
    // 下側の縁は地面に近いので弱める
    rim *= saturate(normal.y * 0.5f + 0.7f);
    return (albedo + 0.25f) * HemisphereAmbientLight(normal) * rim * RIM_STRENGTH;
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

    float size_scale = GetSlimeTypeParams(slimes[input.instance_id].slime_type).size_scale;
    final_color += CalcSlimeScatter(surface.albedo, surface.normal, input.worldpos, view_dir, size_scale) * intensity;
    final_color += CalcSlimeRim(surface.albedo, surface.normal, view_dir);
    return float4(final_color, albedo_color.a);
}

// 影用。VSMainと同じ位置に変形して深度だけを書く（view_projectionはライトの行列）
float4 VSShadow(VSInput input, uint instance_id : SV_InstanceID) : SV_POSITION
{
    float3x3 rot;
    float4 world_pos = SlimeToWorld(input.pos, instance_id, rot);
    return mul(view_projection, world_pos);
}
