#include "../Light.hlsli"
#include "../mesh_common.hlsli"

// 宝箱をインスタンシングで描くシェーダー。
// chest_instances の1要素が宝箱1個分で、TreasureChestSpawnerが位置・スケール・Y軸回転・フタの角度を書き込む。
// 本体とフタは別のメッシュで、フタはis_lidを1にしたマテリアルで描く。World行列は使わない。

cbuffer Params
{
    int is_lid;
}

// SlimeBoom::TreasureChestInstance と同じ並び・大きさ(32バイト)にすること
struct ChestInstance
{
    float3 position;
    float scale;
    // Y軸回転の (sin, cos)
    float2 rotation;
    float lid_angle;
    float padding;
};

// VSとPSは別々にコンパイルされる。registerを省略すると両方がt0になってぶつかるので、必ず指定すること
Texture2D albedo_texture : register(t0);
StructuredBuffer<ChestInstance> chest_instances : register(t1);

// 本体から見たフタの蝶番の位置(フタのメッシュの原点)
static const float3 HINGE_POSITION = float3(0.0f, 0.5f, -0.35f);

struct VSOutput
{
    float4 svpos : SV_POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 worldpos : TEXCOORD1;
};

float3 RotateX(float3 v, float angle)
{
    float s, c;
    sincos(angle, s, c);
    return float3(v.x, v.y * c - v.z * s, v.y * s + v.z * c);
}

float3 RotateY(float3 v, float2 sin_cos)
{
    return float3(v.x * sin_cos.y + v.z * sin_cos.x, v.y, -v.x * sin_cos.x + v.z * sin_cos.y);
}

float3 ToWorld(float3 local_pos, uint instance_id)
{
    const ChestInstance chest = chest_instances[instance_id];
    if (is_lid)
        local_pos = RotateX(local_pos, chest.lid_angle) + HINGE_POSITION;
    return RotateY(local_pos * chest.scale, chest.rotation) + chest.position;
}

VSOutput VSMain(VSInput input, uint instance_id : SV_InstanceID)
{
    const ChestInstance chest = chest_instances[instance_id];
    const float3 normal = is_lid ? RotateX(input.normal, chest.lid_angle) : input.normal;

    VSOutput output;
    output.worldpos = ToWorld(input.pos, instance_id);
    output.svpos = WorldToClip(float4(output.worldpos, 1.0f));
    output.normal = RotateY(normal, chest.rotation);
    output.uv = input.uv;
    return output;
}

float4 PSMain(VSOutput input) : SV_TARGET
{
    const float3 albedo = albedo_texture.Sample(smp, input.uv).rgb;
    if (light_count == 0)
        return float4(albedo, 1.0f);

    const float3 normal = normalize(input.normal);
    const float3 brightness = CalcDiffuseLight(normal, input.worldpos) + HemisphereAmbientLight(normal);
    return float4(albedo * brightness, 1.0f);
}

// 影用。VSMainと同じ位置に置いて深度だけを書く(view_projectionはライトの行列)
float4 VSShadow(VSInput input, uint instance_id : SV_InstanceID) : SV_POSITION
{
    return mul(view_projection, float4(ToWorld(input.pos, instance_id), 1.0f));
}
