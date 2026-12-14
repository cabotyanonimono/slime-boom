#include "../../Light.hlsli"
#include "../../math.hlsli"
#include "../../mesh_common.hlsli"

// 木をインスタンシングで描く単色シェーダー。
// tree_instances の1要素が木1本分で、TreeGeneratorが位置・スケール・Y軸回転を書き込む。
// MeshRendererのWorld行列は使わない(インスタンスの位置がそのままワールド座標)。

cbuffer Color
{
    float4 color;
}

// SlimeBoom::TreeInstance と同じ並び・大きさ(32バイト)にすること
struct TreeInstance
{
    float3 position;
    float scale;
    // Y軸回転の (sin, cos)
    float2 rotation;
    float2 padding;
};

StructuredBuffer<TreeInstance> tree_instances;

struct VSOutput
{
    float4 svpos : SV_POSITION;
    float3 normal : NORMAL;
    float3 worldpos : TEXCOORD0;
    nointerpolation float tint : TEXCOORD1; // 木ごとの明るさの違い
};

static const float TREE_TINT_RANGE = 0.25f;

float3 RotateY(float3 v, float2 sin_cos)
{
    return float3(v.x * sin_cos.y + v.z * sin_cos.x, v.y, -v.x * sin_cos.x + v.z * sin_cos.y);
}

float3 ToWorld(float3 local_pos, uint instance_id)
{
    const TreeInstance tree = tree_instances[instance_id];
    return RotateY(local_pos * tree.scale, tree.rotation) + tree.position;
}

VSOutput VSMain(VSInput input, uint instance_id : SV_InstanceID)
{
    VSOutput output = (VSOutput)0;

    const float3 world_pos = ToWorld(input.pos, instance_id);
    output.svpos = WorldToClip(float4(world_pos, 1.0f));
    output.normal = normalize(RotateY(input.normal, tree_instances[instance_id].rotation));
    output.worldpos = world_pos;
    output.tint = 1.0f + (rand(floor(tree_instances[instance_id].position.xz)) - 0.5f) * 2.0f * TREE_TINT_RANGE;
    return output;
}

float4 PSMain(VSOutput input) : SV_TARGET
{
    if (light_count == 0)
        return color;

    const float3 normal = normalize(input.normal);
    const float3 brightness = CalcDiffuseLight(normal, input.worldpos) + HemisphereAmbientLight(normal);
    return float4(color.rgb * input.tint * brightness, color.a);
}

// 影用。VSMainと同じ位置に置いて深度だけを書く(view_projectionはライトの行列)
float4 VSShadow(VSInput input, uint instance_id : SV_InstanceID) : SV_POSITION
{
    return mul(view_projection, float4(ToWorld(input.pos, instance_id), 1.0f));
}
