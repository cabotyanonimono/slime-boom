// 旧エンジンの設定（半透明、両面、深度は書かない）
// @Cull Off
// @ZWrite Off
// @Blend Alpha
#include "mesh_common.hlsli"

cbuffer Color : register(b0)
{
    float4 main_color;
    float effect_progress;
}

Texture2D _MainTex : register(t0);

MeshVSOutput VSMain(VSInput input)
{
    return TransformStaticMesh(input);
}

float4 PSMain(MeshVSOutput input) : SV_TARGET
{
    // 進行に合わせて模様を横に流しながら消していく
    float2 scrolled_uv = input.uv;
    scrolled_uv.x -= effect_progress * 1.5f - 1.0f;

    float alpha = _MainTex.Sample(SmpClamp, scrolled_uv).r;
    alpha = saturate(alpha - effect_progress) * input.color.a;

    if (alpha <= 0.0f)
        discard;

    return float4(main_color.rgb, alpha);
}
