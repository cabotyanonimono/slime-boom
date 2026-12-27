#ifndef __EXP_HLSLI__
#define __EXP_HLSLI__

struct Exp
{
    float3 pos;
    float3 start_pos;
    float time;
    uint is_active;
};

// 結晶を地面から浮かせる高さと、上下にゆれる幅
static const float HOVER_HEIGHT = 1.6f;
static const float BOB_HEIGHT = 0.25f;

#endif