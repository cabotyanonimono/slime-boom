#pragma once
#include "../Slime/slime_simulation_component.h"
#include "terrain_grid_component.h"
#include "Asset/asset_ptr.h"
#include "Components/component.h"
#include "Components/mesh_renderer.h"
#include "Components/transform.h"
#include <CaboRenderingSystem/RHI/gpu_resources.h>

namespace SlimeBoom
{
// タイトル画面の背景に、主人公へ押し寄せるスライムの大群を並べるComponent。
// ゲーム本編のスライムと同じMaterialで描くが、当たり判定やAIは持たず、その場で跳ねるだけ。
class TitleSlimeCrowd : public engine::Component
{
    // 並べたスライム1体分の、跳ね方の情報
    struct Hop
    {
        float ground_y;
        float speed;
        float phase;
    };

    engine::AssetPtr<engine::MeshRenderer> m_slime_renderer_;
    engine::AssetPtr<engine::Transform> m_camera_;
    engine::AssetPtr<engine::Transform> m_target_;
    engine::AssetPtr<TerrainGridComponent> m_terrain_;

    int m_slime_count_ = 500;
    int m_seed_ = 1;
    float m_min_distance_ = 3.0f;
    float m_max_distance_ = 60.0f;
    // 横方向の広がり。カメラから1m離れるごとに、左右へ何mまで並べるか
    float m_spread_ = 1.4f;
    float m_spacing_ = 0.8f;
    float m_target_clear_radius_ = 1.2f;
    float m_hop_height_ = 0.35f;
    // メニューの文字と重ならないように空けておく範囲。カメラからの距離と、左右の範囲(1m離れるごとの横位置。左がマイナス)
    float m_menu_clear_distance_ = 13.0f;
    Vector2 m_menu_clear_side_ = Vector2(-1.15f, -0.15f);

    std::vector<SlimeData> m_slimes_;
    std::vector<Hop> m_hops_;
    CRS::Buffer m_slime_buffer_;
    CRS::Buffer m_slime_type_params_buffer_;
    float m_time_ = 0.0f;
    bool m_is_placed_ = false;

    /// スライムを並べて、描画に使うバッファを登録する。
    void Place();

public:
    void OnInspectorGui() override;
    /// 地形ができるのを待ってからスライムを並べ、以降は毎フレーム跳ねさせる。
    void OnUpdate() override;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_slime_renderer_),
            CEREAL_NVP(m_camera_),
            CEREAL_NVP(m_target_),
            CEREAL_NVP(m_terrain_),
            CEREAL_NVP(m_slime_count_),
            CEREAL_NVP(m_seed_),
            CEREAL_NVP(m_min_distance_),
            CEREAL_NVP(m_max_distance_),
            CEREAL_NVP(m_spread_),
            CEREAL_NVP(m_spacing_),
            CEREAL_NVP(m_target_clear_radius_),
            CEREAL_NVP(m_hop_height_),
            CEREAL_NVP(m_menu_clear_distance_),
            CEREAL_NVP(m_menu_clear_side_)
        );
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::TitleSlimeCrowd, 1)
