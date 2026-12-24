#pragma once
#include "Asset/asset_ptr.h"
#include "Components/component.h"
#include "../Player/player_component.h"

namespace SlimeBoom
{
// プレイヤーがダメージを受けたときに、画面の縁を赤くするポストエフェクトの設定。
// 描画はブルームの合成(composite_blur.compute)の中で行う。GameObjectを非アクティブにすると赤くならなくなる。
class DamageFlashEffect : public engine::Component
{
    engine::AssetPtr<PlayerComponent> m_player_;

    // 赤くなる強さの最大(0..1)
    float m_max_intensity_ = 0.7f;
    // 1回のダメージで最大の何割まで赤くするか(0..1)。ダメージが続くと最大まで濃くなる
    float m_hit_intensity_ = 0.6f;
    // ダメージを受けなくなってから赤みが消えるまでの時間(秒)
    float m_fade_time_ = 0.5f;
    // 赤くならない画面中央の範囲(0..1)。大きいほど縁だけが赤くなる
    float m_vignette_radius_ = 0.4f;
    // 赤の色
    Color m_color_ = Color(0.85f, 0.02f, 0.02f, 1.0f);

    // 今の赤みの強さ(0..1)
    float m_intensity_ = 0.0f;
    // 前のOnUpdateのあとにダメージを受けたか
    bool m_is_damaged_ = false;
    size_t m_take_damage_token_ = 0;

    /// シェーダーに渡す赤みを0にする。
    static void Clear();

public:
    void OnInspectorGui() override;
    /// プレイヤーの被ダメージのイベントを登録する。
    void OnStart() override;
    /// ダメージを受けていたら赤みを強め、時間とともに弱めてシェーダーに渡す。
    /// ポーズ中やレベルアップ中も赤みが消えるよう、TimeScaleを掛けない経過時間で弱める。
    void OnUpdate() override;
    /// 無効の間に受けたダメージで赤くならないよう、被ダメージの記録を消す。
    void OnEnabled() override;
    void OnDisabled() override;
    /// イベントの登録を解除し、他のシーンに影響しないよう赤みを消す。
    void OnDestroy() override;

    template <class Archive>
    void serialize(Archive &ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_player_),
            CEREAL_NVP(m_max_intensity_),
            CEREAL_NVP(m_hit_intensity_),
            CEREAL_NVP(m_fade_time_),
            CEREAL_NVP(m_vignette_radius_),
            CEREAL_NVP(m_color_)
        );
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::DamageFlashEffect, 1)
