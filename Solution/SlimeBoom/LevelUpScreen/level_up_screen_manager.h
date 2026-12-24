#pragma once
#include "card_controller.h"
#include "../UI/ui_button.h"
#include "Asset/asset_ptr.h"
#include "Audio/audio_source_component.h"
#include "Components/component.h"
#include "Components/text_renderer.h"

namespace SlimeBoom
{
// レベルアップ画面の開始と終了を制御するComponent。
// 画面の表示中はTimeScaleを0にしてゲームを止め、マウスを解放する。
class LevelUpScreenManager final : public engine::Component
{
    float m_button_enable_delay_ = 0.5f;

    engine::AssetPtr<CardController> m_card_controller_;
    engine::AssetPtr<LevelUpController> m_level_up_controller_;
    engine::AssetPtr<engine::GameObject> m_level_up_ui_object_;
    engine::AssetPtr<engine::TextRenderer> m_timer_text_;
    engine::AssetPtr<engine::TextRenderer> m_hp_text_;
    engine::AssetPtr<engine::TextRenderer> m_level_text_;
    engine::AssetPtr<engine::AudioSourceComponent> m_level_up_sound_;
    // レベルアップ画面の表示中だけ隠す、操作方法のパネル。未設定でも動作する。
    engine::AssetPtr<engine::GameObject> m_controls_panel_;
    std::array<engine::AssetPtr<ui::UIButton>, CardController::kCardCount> m_buttons_;

    /// レベルアップ音を鳴らし、マウスを解放してカードを抽選し、TimeScaleを0にしてレベルアップのUIを表示する。HUDのテキストは透明にして隠し、操作方法のパネルも隠す。
    engine::Task ScreenStart() const;
    /// 1フレーム待ってからマウスをロックし、TimeScaleを戻してUIを閉じる。HUDのテキストと操作方法のパネルも表示に戻す。
    engine::Task ScreenEnd() const;

    ///ボタンを指定の時間待ってからEnable状態にする。
    engine::Task DelayButtonEnable() const;

public:
    void OnInspectorGui() override;
    /// レベルアップの通知で画面を開始し、いずれかのカードボタンが押されたら画面を終了するよう登録する。
    void OnStart() override;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_card_controller_),
            CEREAL_NVP(m_level_up_controller_),
            CEREAL_NVP(m_level_up_ui_object_)
        );

        if (version >= 2)
        {
            ar(
                CEREAL_NVP(m_buttons_)
            );
        }

        if (version >= 3)
        {
            ar(
                CEREAL_NVP(m_timer_text_),
                CEREAL_NVP(m_hp_text_),
                CEREAL_NVP(m_level_text_)
            );
        }

        if (version >= 4)
        {
            ar(
                CEREAL_NVP(m_button_enable_delay_)
            );
        }

        if (version >= 5)
        {
            ar(
                CEREAL_NVP(m_level_up_sound_)
            );
        }

        if (version >= 6)
        {
            ar(
                CEREAL_NVP(m_controls_panel_)
            );
        }
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::LevelUpScreenManager, 6)
