#pragma once
#include "map_size_component.h"
#include "terrain_grid_component.h"
#include "tree_generator.h"
#include "../Exp/exp_simulation_component.h"
#include "../Player/player_data_component.h"
#include "Asset/asset_ptr.h"
#include "Components/component.h"
#include "Components/transform.h"
#include "Rendering/font_data.h"
#include "Rendering/material.h"
#include "Rendering/mesh.h"
#include "Rendering/texture2d.h"
#include "CaboRenderingSystem/Scene/mesh_renderer_data_store.h"
#include <CaboRenderingSystem/RHI/gpu_resources.h>

namespace SlimeBoom
{
// 宝箱1個分のインスタンスデータ。Resources/TreasureChest/treasure_chest.hlsl の ChestInstance と同じ並び・大きさにすること
struct TreasureChestInstance
{
    Vector3 position;
    float scale;
    Vector2 rotation;
    float lid_angle;
    float padding;
};
static_assert(sizeof(TreasureChestInstance) == 32, "TreasureChestInstance must match ChestInstance in treasure_chest.hlsl");

// マップ上に宝箱をランダム配置し、近くでEキーを押すと開くようにするComponent。
// 開けると「経験値の放出」「マップ全体の経験値の回収」「HP回復」のどれか1つが同じ確率で発動し、出たものを画面に表示する。
// 1個ずつ描画するとGPUの描画枠があふれるので、全部の本体とフタをそれぞれ1回のインスタンシングで描く。
class TreasureChestSpawner : public engine::Component
{
    struct Chest
    {
        Vector3 position;
        float yaw = 0.0f;
        bool is_opened = false;
        // 開き始めてからの時間(秒)
        float open_time = 0.0f;
    };

    // 宝箱から出るもの
    enum class Reward
    {
        kExp,
        kCollectAll,
        // 回復できないときに抽選から外すので、最後に置くこと
        kHeal,
        kCount
    };

    // 本体とフタの描画に使うもの
    struct Part
    {
        engine::AssetPtr<engine::Material> material;
        CRS::MeshRendererId renderer_id;
    };

    engine::AssetPtr<TerrainGridComponent> m_terrain_;
    // 配置する範囲。設定しなければTerrain全体に置く
    engine::AssetPtr<MapSizeComponent> m_map_size_;
    // 木と重ならないようにするために使う
    engine::AssetPtr<TreeGenerator> m_tree_generator_;
    engine::AssetPtr<engine::Transform> m_player_transform_;
    engine::AssetPtr<PlayerDataComponent> m_player_data_;
    engine::AssetPtr<ExpSimulationComponent> m_exp_simulation_;
    engine::AssetPtr<engine::Mesh> m_body_mesh_;
    engine::AssetPtr<engine::Mesh> m_lid_mesh_;
    engine::AssetPtr<engine::Texture2D> m_texture_;
    engine::AssetPtr<engine::FontData> m_font_;

    int m_chest_count_ = 80;
    // 宝箱どうしの最小の間隔(m)
    float m_min_spacing_ = 100.0f;
    // 配置範囲の外周から宝箱を置かない幅(m)
    float m_edge_margin_ = 30.0f;
    // プレイヤーの初期位置の周りで宝箱を置かない半径(m)
    float m_clear_radius_ = 25.0f;
    float m_scale_ = 4.0f;
    // Eキーで開けられる距離(m)
    float m_interact_range_ = 7.0f;
    // 最大HPに対する回復量の割合
    float m_heal_ratio_ = 0.5f;
    int m_exp_count_ = 30;
    // 経験値の回収範囲を広げておく時間(秒)
    float m_collect_duration_ = 3.0f;

    bool m_is_generated_ = false;
    std::vector<Chest> m_chests_;
    Part m_body_;
    Part m_lid_;
    CRS::Buffer m_instance_buffer_;

    // 最後に開けた宝箱から出たものの表示と、表示を始めてからの時間(秒)
    std::string m_reward_text_;
    Color m_reward_color_;
    float m_reward_time_ = 0.0f;

    /// 位置(x, z)に宝箱を置ける場合、heightに地表の高さを入れてtrueを返す。
    bool TryGetPlacementHeight(float x, float z, float& height) const;
    /// 宝箱の位置を決めて、当たり判定を作る。
    void Generate();
    void CreateColliders();
    /// 描画に使うバッファと、本体・フタのマテリアルを作る。
    void CreateRenderResources();
    void SubmitPart(Part& part, const engine::AssetPtr<engine::Mesh>& mesh) const;
    /// Eキーで開けられる、プレイヤーに一番近い宝箱を返す。なければnullptr。
    Chest* FindInteractable();
    /// 宝箱を開け始め、ランダムに選んだ1つの効果を発動する。回復できないときは、回復は選ばれない。
    void Open(Chest& chest);
    /// ワールド座標の位置に重ねて、画面に文字を描く。
    void DrawWorldText(const Vector3& position, const std::string& text, const Color& color, float scale) const;
    void DrawPrompt(const Chest& chest) const;
    /// 宝箱から出たものを、プレイヤーの頭上に一定時間表示する。
    void DrawReward() const;
    /// 宝箱の位置とフタの角度をGPUへ送り、描画に登録する。
    void SubmitRenderers();
    void RemoveRenderers();

public:
    void OnInspectorGui() override;
    void OnUpdate() override;
    void OnDisabled() override;
    void OnDestroy() override;

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_terrain_),
            CEREAL_NVP(m_map_size_),
            CEREAL_NVP(m_tree_generator_),
            CEREAL_NVP(m_player_transform_),
            CEREAL_NVP(m_player_data_),
            CEREAL_NVP(m_exp_simulation_),
            CEREAL_NVP(m_body_mesh_),
            CEREAL_NVP(m_lid_mesh_),
            CEREAL_NVP(m_texture_),
            CEREAL_NVP(m_font_),
            CEREAL_NVP(m_chest_count_),
            CEREAL_NVP(m_min_spacing_),
            CEREAL_NVP(m_edge_margin_),
            CEREAL_NVP(m_clear_radius_),
            CEREAL_NVP(m_scale_),
            CEREAL_NVP(m_interact_range_),
            CEREAL_NVP(m_heal_ratio_),
            CEREAL_NVP(m_exp_count_),
            CEREAL_NVP(m_collect_duration_)
        );
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::TreasureChestSpawner, 1)
