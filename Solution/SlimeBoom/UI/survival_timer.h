#pragma once
#include "ui_data_provider.h"
#include "Asset/asset_ptr.h"
#include "Components/component.h"
#include "Components/text_renderer.h"

namespace SlimeBoom
{
// 残り時間を「分:秒」の形式でテキストに表示するタイマー。
class SurvivalTimer : public engine::Component
{
    static constexpr float kSecondsPerMinute = 60.0f;
    
    float m_seconds_ = 0.0f;

    engine::AssetPtr<engine::TextRenderer> m_text_renderer_;
    engine::AssetPtr<UiDataProvider> m_ui_data_provider_;

public:
    void OnInspectorGui() override;
    void OnStart() override;
    void OnUpdate() override;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_text_renderer_)
        );

        if (version >= 2)
        {
            ar(
                CEREAL_NVP(m_ui_data_provider_)
            );
        }
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::SurvivalTimer, 2)
