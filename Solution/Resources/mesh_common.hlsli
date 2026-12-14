#ifndef __MESH_COMMON_HLSLI__
#define __MESH_COMMON_HLSLI__

// メッシュを描くシェーダーで共通の頂点処理。

#include "engine.hlsli"

struct MeshVSOutput
{
    float4 svpos : SV_POSITION;
    float3 normal : NORMAL;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
    float3 worldpos : TEXCOORD1;
};

// 頂点をボーンで変形する。ボーンを持たない頂点は変形しない
void SkinVertex(VSInput input, inout float4 position, inout float3 normal, inout float3 tangent)
{
    float4 skinned_position = 0;
    float3 skinned_normal = 0;
    float3 skinned_tangent = 0;

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        float weight = input.bone_weight[i];
        if (weight > 0)
        {
            float4x4 bone = BoneMatrices[input.bone_id[i]];
            skinned_position += mul(bone, position) * weight;
            skinned_normal += mul((float3x3)bone, normal) * weight;
            skinned_tangent += mul((float3x3)bone, tangent) * weight;
        }
    }

    if (input.bones_per_vertex != 0)
    {
        position = skinned_position;
        normal = skinned_normal;
        tangent = skinned_tangent;
    }
}

float4 WorldToClip(float4 world_pos)
{
    return mul(Proj, mul(View, world_pos));
}

// ワールド座標と、ローカルの法線から出力を作る
MeshVSOutput MakeMeshOutput(VSInput input, float4 world_pos, float3 local_normal)
{
    MeshVSOutput output;
    output.svpos = WorldToClip(world_pos);
    output.normal = normalize(mul((float3x3)World, local_normal));
    output.color = input.color;
    output.uv = input.uv;
    output.worldpos = world_pos.xyz;
    return output;
}

// スキニングしないメッシュ
MeshVSOutput TransformStaticMesh(VSInput input)
{
    return MakeMeshOutput(input, mul(World, float4(input.pos, 1.0f)), input.normal);
}

// スキニングするメッシュ（ボーンがなければTransformStaticMeshと同じ）
MeshVSOutput TransformSkinnedMesh(VSInput input)
{
    float4 local_pos = float4(input.pos, 1.0f);
    float3 local_normal = input.normal;
    float3 local_tangent = input.tangent.xyz;
    SkinVertex(input, local_pos, local_normal, local_tangent);
    return MakeMeshOutput(input, mul(World, local_pos), local_normal);
}

#endif
