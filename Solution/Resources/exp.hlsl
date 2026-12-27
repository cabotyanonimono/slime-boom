#include "Light.hlsli"
#include "exp.hlsli"
#include "mesh_common.hlsli"

Texture2D MainTex : register(t0);
StructuredBuffer<Exp> exps : register(t1);

// 非アクティブな経験値を飛ばす、画面外の位置
static const float4 OFFSCREEN_POSITION = float4(-100000000.0f, 0.0f, 0.0f, 0.0f);

// 上下にゆれる速さと、回る速さ（高さとゆれる幅は exp.hlsli）
static const float BOB_SPEED = 2.5f;
static const float SPIN_SPEED = 1.8f;

// 影の中でも見えるように、結晶そのものが光る強さ
static const float GLOW_BRIGHTNESS = 0.55f;
static const float DIFFUSE_BRIGHTNESS = 0.35f;
static const float RIM_BRIGHTNESS = 0.6f;
static const float GLINT_BRIGHTNESS = 0.6f;

// 並んだ結晶の動きがそろわないように、1個ごとにずらす角度
float ExpPhase(uint instance_id)
{
    return instance_id * 2.4f;
}

float3 SpinY(float3 v, uint instance_id)
{
    float s, c;
    sincos(time.x * SPIN_SPEED + ExpPhase(instance_id), s, c);
    return float3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c);
}

// 経験値の頂点をワールド座標に変換する（VSMainとVSShadowで共通）
// 動かし方を変えたら、カリング用の球(exp_bounds.compute)からはみ出さないか確かめること
float4 ExpToWorld(float3 pos, uint instance_id)
{
    float3 world_pos = SpinY(pos, instance_id) + exps[instance_id].pos;
    world_pos.y += HOVER_HEIGHT + sin(time.x * BOB_SPEED + ExpPhase(instance_id)) * BOB_HEIGHT;
    return mul(World, float4(world_pos, 1.0f));
}

MeshVSOutput VSMain(VSInput input, uint instance_id : SV_InstanceID)
{
    instance_id = ResolveInstanceId(instance_id);

    if (exps[instance_id].is_active == false)
    {
        MeshVSOutput output = (MeshVSOutput)0;
        output.svpos = OFFSCREEN_POSITION;
        return output;
    }
    return MakeMeshOutput(input, ExpToWorld(input.pos, instance_id), SpinY(input.normal, instance_id));
}

float4 PSMain(MeshVSOutput input) : SV_Target
{
    const float3 albedo = MainTex.Sample(smp, input.uv).rgb;
    const float3 normal = normalize(input.normal);
    const float3 to_camera = normalize(camera_pos - input.worldpos);
    const float n_dot_v = saturate(dot(normal, to_camera));

    // 面の向きで明るさを変えて、宝石のカットを見せる。上ほど明るくする
    const float facet = 0.5f + 0.5f * dot(normal, normalize(float3(0.5f, 0.7f, 0.5f)));
    float3 color = albedo * GLOW_BRIGHTNESS * facet * lerp(0.6f, 1.3f, input.uv.y);
    color += albedo * CalcDiffuseLight(normal, input.worldpos) * DIFFUSE_BRIGHTNESS;

    // ふちの光と、面がカメラを向いた瞬間のきらめき
    color += lerp(albedo, 1.0f, 0.5f) * pow(1.0f - n_dot_v, 3.0f) * RIM_BRIGHTNESS;
    color += pow(n_dot_v, 48.0f) * GLINT_BRIGHTNESS;
    return float4(color, 1.0f);
}

// 影用。VSMainと同じ位置に置いて深度だけを書く（view_projectionはライトの行列）
float4 VSShadow(VSInput input, uint instance_id : SV_InstanceID) : SV_POSITION
{
    instance_id = ResolveInstanceId(instance_id);

    // 非アクティブな経験値は影も落とさない
    if (exps[instance_id].is_active == false)
        return OFFSCREEN_POSITION;

    return mul(view_projection, ExpToWorld(input.pos, instance_id));
}
