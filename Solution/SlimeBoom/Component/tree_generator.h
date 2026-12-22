#pragma once
#include "terrain_grid_component.h"
#include "Asset/asset_ptr.h"
#include "Components/component.h"
#include "Components/mesh_renderer.h"
#include "Components/transform.h"

namespace SlimeBoom
{
// 木1本分のインスタンスデータ。Resources/Floor/Tree/tree_instanced.hlsl の TreeInstance と同じ並び・大きさにすること
struct TreeInstance
{
    Vector3 position;
    float scale;
    Vector2 rotation;
    Vector2 padding;
};
static_assert(sizeof(TreeInstance) == 32, "TreeInstance must match TreeInstance in tree_instanced.hlsl");

// マップ全体に木をランダム配置するComponent。
// 当たり判定: 木ごとに子GameObjectを作りCapsuleColliderを付ける。Rigidbodyは親の"TreeColliders"に1つだけ付けて、
// 木ごとにRigidbodyを付けたときにTriggerのペアが木の数の2乗に比例して増えるのを防いでいる。
// 配置範囲はTerrainが設定されていればその全体、なければこのGameObjectを中心にArea Sizeの正方形になる。
class TreeGenerator : public engine::Component
{
    engine::AssetPtr<TerrainGridComponent> m_terrain_;
    engine::AssetPtr<engine::MeshRenderer> m_tree_renderer_;
    // 木の周りを空けておく対象(プレイヤーなど)。設定しなければ空けない
    engine::AssetPtr<engine::Transform> m_clear_target_;

    int m_tree_count_ = 1000;
    uint32_t m_seed_ = 0;
    // 木どうしの最小の間隔(m)
    float m_min_spacing_ = 10.0f;
    // マップの外周から木を置かない幅(m)
    float m_edge_margin_ = 10.0f;
    // Clear Targetの周りで木を置かない半径(m)
    float m_clear_radius_ = 15.0f;
    // Terrainがないときの配置範囲(一辺, m)
    float m_area_size_ = 500.0f;
    // trueなら坂のセルには置かない
    bool m_flat_only_ = true;
    float m_min_scale_ = 0.8f;
    float m_max_scale_ = 1.2f;
    // 当たり判定の幹の半径と高さ(スケール1のとき)
    float m_collider_radius_ = 0.5f;
    float m_collider_height_ = 6.0f;

    bool m_is_generated_ = false;
    std::vector<TreeInstance> m_instances_;
    // 描画用バッファをマテリアルへ送り終えたか
    bool m_is_uploaded_ = false;

    /// 配置候補の位置(x, z)に木を置ける場合、heightにその地表の高さを入れてtrueを返す。置けない場合はfalseを返す。
    bool TryGetPlacementHeight(float x, float z, float& height) const;
    /// 木の当たり判定用のGameObjectを1本作り、CapsuleColliderを付ける。
    void CreateTreeCollider(const std::shared_ptr<engine::Transform>& parent, int index,
                            const Vector3& position, float scale) const;
    /// 木の位置を決めて、全ての木の当たり判定とインスタンスデータを作る。
    void Generate();
    /// インスタンスデータをTree Rendererの全マテリアルへ送る。
    /// マテリアルにバッファがまだ無い(一度も描画されていない)ときはfalseを返すので、次のフレームでやり直す。
    bool UploadInstances() const;

public:
    void OnInspectorGui() override;
    void OnUpdate() override;

    /// 木の配置が終わったかどうかを返す。
    [[nodiscard]] bool IsGenerated() const { return m_is_generated_; }
    /// 配置した木の一覧を返す。
    [[nodiscard]] const std::vector<TreeInstance>& GetInstances() const { return m_instances_; }

    template <class Archive>
    void serialize(Archive& ar, const uint32_t version)
    {
        ar(
            cereal::base_class<Component>(this),
            CEREAL_NVP(m_terrain_),
            CEREAL_NVP(m_tree_renderer_),
            CEREAL_NVP(m_clear_target_),
            CEREAL_NVP(m_tree_count_),
            CEREAL_NVP(m_seed_),
            CEREAL_NVP(m_min_spacing_),
            CEREAL_NVP(m_edge_margin_),
            CEREAL_NVP(m_clear_radius_),
            CEREAL_NVP(m_area_size_),
            CEREAL_NVP(m_flat_only_),
            CEREAL_NVP(m_min_scale_),
            CEREAL_NVP(m_max_scale_),
            CEREAL_NVP(m_collider_radius_),
            CEREAL_NVP(m_collider_height_)
        );
    }
};
}

CEREAL_CLASS_VERSION(SlimeBoom::TreeGenerator, 1)
