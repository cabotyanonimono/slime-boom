// 旧エンジンの設定（半透明、両面）
// @Cull Off
// @Blend Alpha
#include "mesh_common.hlsli"

cbuffer Alpha : register(b0)
{
    float alpha;
};

Texture2D _MainTex : register(t0);

MeshVSOutput VSMain(VSInput input)
{
    return TransformSkinnedMesh(input);
}

float4 PSMain(MeshVSOutput input) : SV_TARGET
{
    float4 main_color = _MainTex.Sample(smp, input.uv);
    return float4(main_color.rgb, main_color.a * alpha);
}
