#pragma once
#include "Asset/asset_ptr.h"
#include "Rendering/texture2d.h"

namespace SlimeBoom
{
// カードの見た目に使うテクスチャ(アイコン・名前・説明・背景・ツールチップ)をまとめたデータ。
struct CardData : engine::Inspectable
{
    engine::AssetPtr<engine::Texture2D> icon;
    engine::AssetPtr<engine::Texture2D> name;
    engine::AssetPtr<engine::Texture2D> description;
    engine::AssetPtr<engine::Texture2D> background;
    // レベルアップ画面のステータス一覧で、アイコンにカーソルを合わせたときに出す画像
    engine::AssetPtr<engine::Texture2D> tooltip;

    void OnInspectorGui() override;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            CEREAL_NVP(icon)
        );

        if (version >= 2)
        {
            ar(
                CEREAL_NVP(name),
                CEREAL_NVP(description)
            );
        }

        if (version >= 3)
        {
            ar(
                CEREAL_NVP(background)
            );
        }

        if (version >= 4)
        {
            ar(
                CEREAL_NVP(tooltip)
            );
        }
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::CardData, 4)