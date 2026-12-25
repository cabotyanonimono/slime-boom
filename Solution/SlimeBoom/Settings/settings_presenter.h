#pragma once
#include "settings_model.h"
#include "settings_view.h"
#include "Asset/asset_ptr.h"
#include "Components/component.h"

namespace SlimeBoom
{
// 設定画面(SettingsView)の操作を設定データ(SettingsModel)に反映し、ゲームへの適用と保存を行うComponent。
class SettingsPresenter : public engine::Component
{
    // 1回のボタン操作で変わる音量(%)
    static constexpr int kVolumeStep = 10;

    engine::AssetPtr<SettingsView> m_view_;
    SettingsModel m_model_;

    /// 音量を1段階変える。
    void ChangeVolume(int direction);
    /// 画面サイズを隣の選択肢に変える。端まで来たら変えない。
    void ChangeScreenSize(int direction);

public:
    void OnInspectorGui() override;
    /// 保存された設定を表示し、ボタンに設定を変える処理を登録する。
    void OnStart() override;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_view_)
        );
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::SettingsPresenter, 1)
