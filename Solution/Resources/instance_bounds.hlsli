#ifndef __INSTANCE_BOUNDS_HLSLI__
#define __INSTANCE_BOUNDS_HLSLI__

// GPUカリングで使う、インスタンスごとの包む球を計算するシェーダーの共通定義。
// 球が小さすぎると、画面の端で見えているものが消える。迷ったら大きめにすること。
// 値はC++側の InstanceBounds(instance_bounds.h)が設定する。

cbuffer InstanceBoundsParams : register(b2)
{
    float4x4 renderer_world;    // MeshRendererのWorldMatrix
    float renderer_scale;       // renderer_worldの拡大率（XYZで一番大きいもの）
    float mesh_radius;          // Meshの原点から、一番遠い頂点までの距離
    uint bounds_count;          // 計算するインスタンスの数
}

RWStructuredBuffer<float4> instance_bounds : register(u0); // xyz: ワールド座標の中心, w: 半径。負なら描かない

#endif
