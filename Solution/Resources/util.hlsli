#ifndef __UTIL_HLSLI__
#define __UTIL_HLSLI__

#include "engine.hlsli"
#include "math.hlsli"

float3 CalcNormalWithNormalMap(Texture2D normal_map, float2 uv, float3 normal, float3 tangent, float tangent_sign)
{
    float3 raw_color = normal_map.Sample(smp, uv).rgb;
    float3 local_normal = raw_color * 2.0f - 1.0f;

    float3 n = normalize(normal);
    float3 t = normalize(tangent - n * dot(n, tangent));
    float3 b = cross(n, t) * tangent_sign;

    float3x3 tbn = float3x3(t, b, n);
    float3 world_normal = normalize(mul(local_normal, tbn));

    return world_normal;
}

float3x3 LookRotation(float3 forward, float3 up)
{
    float3 z = forward;
    float3 x = normalize(cross(up, z));
    float3 y = cross(z, x);

    return float3x3(
        x.x, y.x, z.x,
        x.y, y.y, z.y,
        x.z, y.z, z.z
    );
}

#endif
