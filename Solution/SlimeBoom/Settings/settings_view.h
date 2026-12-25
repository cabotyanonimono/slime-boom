#pragma once
#include "settings_model.h"
#include "../UI/ui_button.h"
#include "Asset/asset_ptr.h"
#include "Components/component.h"
#include "Components/text_renderer.h"

namespace SlimeBoom
{
// 設定画面のボタンと、設定値の文字を保持するComponent。
class SettingsView : public engine::Component
{
    engine::AssetPtr<ui::UIButton> m_volume_down_button_;
    engine::AssetPtr<ui::UIButton> m_volume_up_button_;
    engine::AssetPtr<ui::UIButton> m_screen_size_prev_button_;
    engine::AssetPtr<ui::UIButton> m_screen_size_next_button_;
    engine::AssetPtr<engine::TextRenderer> m_volume_text_;
    engine::AssetPtr<engine::TextRenderer> m_screen_size_text_;

    /// 文字列を差し替え、positionが文字列の中央になるように原点を更新する。
    static void SetCenteredText(const engine::AssetPtr<engine::TextRenderer>& text_renderer, const std::string& text);

public:
    void OnInspectorGui() override;

    /// 音量のボタンが押されたときに呼ばれるコールバックを登録する。
    /// @param callback 下げるときは-1、上げるときは1を引数に呼ばれる
    void AddVolumeEventListener(const std::function<void(int)>& callback) const;
    /// 画面サイズのボタンが押されたときに呼ばれるコールバックを登録する。
    /// @param callback 前の選択肢は-1、次の選択肢は1を引数に呼ばれる
    void AddScreenSizeEventListener(const std::function<void(int)>& callback) const;

    /// 設定値を文字で表示する。
    void Show(const SettingsModel& model) const;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_volume_down_button_),
            CEREAL_NVP(m_volume_up_button_),
            CEREAL_NVP(m_screen_size_prev_button_),
            CEREAL_NVP(m_screen_size_next_button_),
            CEREAL_NVP(m_volume_text_),
            CEREAL_NVP(m_screen_size_text_)
        );
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::SettingsView, 1)
