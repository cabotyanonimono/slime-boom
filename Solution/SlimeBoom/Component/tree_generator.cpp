#include "pch.h"
#include "tree_generator.h"

#include <random>
#include <unordered_map>

#include "game_object.h"
#include "gui.h"
#include "Components/mesh_renderer.h"
#include "Physics/capsule_collider.h"
#include "Physics/rigidbody_component.h"
#include "Rendering/material.h"
#include "Rendering/material_block.h"

namespace SlimeBoom
{
namespace
{
// 最小間隔の判定用に、置いた木を間隔ごとのマスに分けて持つ
class SpacingGrid
{
    float m_cell_;
    std::unordered_map<int64_t, std::vector<Vector2>> m_cells_;

    [[nodiscard]] int64_t Key(const int x, const int z) const
    {
        return (static_cast<int64_t>(x) << 32) ^ static_cast<uint32_t>(z);
    }

    [[nodiscard]] int CellIndex(const float v) const
    {
        return static_cast<int>(std::floor(v / m_cell_));
    }
                                                                                                                                                                    
public:
    explicit SpacingGrid(const float cell) : m_cell_(std::max(cell, 0.01f))
    {
    }

    // 周囲min_spacing以内に既に木があるならtrue
    [[nodiscard]] bool HasNeighbor(const Vector2& p, const float min_spacing) const
    {
        const int cx = CellIndex(p.x);
        const int cz = CellIndex(p.y);
        const float min_sq = min_spacing * min_spacing;
        for (int dz = -1; dz <= 1; ++dz)
        {
            for (int dx = -1; dx <= 1; ++dx)
            {
                const auto it = m_cells_.find(Key(cx + dx, cz + dz));
                if (it == m_cells_.end())
                    continue;
                for (const auto& other : it->second)
                {
                    if ((other - p).LengthSquared() < min_sq)
                        return true;
                }
            }
        }
        return false;
    }

    void Add(const Vector2& p)
    {
        m_cells_[Key(CellIndex(p.x), CellIndex(p.y))].push_back(p);
    }
};
}

bool TreeGenerator::TryGetPlacementHeight(const float x, const float z, float& height) const
{
    if (const auto target = m_clear_target_.CastedLock())
    {
        const auto t = target->Position();
        const Vector2 d(x - t.x, z - t.z);
        if (d.LengthSquared() < m_clear_radius_ * m_clear_radius_)
            return false;
    }

    const auto terrain = m_terrain_.CastedLock();
    if (terrain == nullptr || terrain->GetGrid().empty())
    {
        height = GameObject()->Transform()->Position().y;
        return true;
    }

    if (m_flat_only_)
    {
        const auto origin = terrain->GameObject()->Transform()->Position();
        const int size = static_cast<int>(terrain->GetGridSize());
        const float cell = terrain->GetCellSize();
        const float half = static_cast<float>(size) * cell * 0.5f;
        const int gx = static_cast<int>(std::floor((x - origin.x + half) / cell));
        const int gz = static_cast<int>(std::floor((z - origin.z + half) / cell));
        if (gx < 0 || gz < 0 || gx >= size || gz >= size)
            return false;
        if (terrain->GetGrid()[gz][gx].type != kCellType::kFlat)
            return false;
    }

    height = terrain->SampleWorldHeight(x, z);
    return true;
}

void TreeGenerator::CreateTreeCollider(const std::shared_ptr<engine::Transform>& parent, const int index,
                                       const Vector3& position, const float scale) const
{
    const auto tree = Instantiate<engine::GameObject>("Tree_" + std::to_string(index));
    tree->Transform()->SetParent(parent);
    tree->Transform()->SetPosition(position);
 
    const float radius = m_collider_radius_ * scale;
    const float total_height = std::max(m_collider_height_ * scale, radius * 2.0f + 0.01f);
    const auto collider = tree->AddComponent<engine::CapsuleCollider>();
    collider->SetRadius(radius);
    collider->SetHeight((total_height - radius * 2.0f) * 2.0f);
    collider->SetOffset(Vector3(0.0f, total_height * 0.5f, 0.0f));
}

void TreeGenerator::Generate()
{
    m_is_generated_ = true;

    Vector3 center = GameObject()->Transform()->Position();
    float half = m_area_size_ * 0.5f;
    if (const auto terrain = m_terrain_.CastedLock(); terrain != nullptr && !terrain->GetGrid().empty())
    {
        center = terrain->GameObject()->Transform()->Position();
        half = static_cast<float>(terrain->GetGridSize()) * terrain->GetCellSize() * 0.5f;
    }
    half -= m_edge_margin_;
    if (half <= 0.0f || m_tree_count_ <= 0)
        return;

    const auto colliders_root = engine::Object::Instantiate<engine::GameObject>("TreeColliders");
    colliders_root->Transform()->SetParent(GameObject()->Transform());
    colliders_root->Transform()->SetPosition(center);
    colliders_root->AddComponent<engine::RigidbodyComponent>();

    std::mt19937 engine(m_seed_);
    std::uniform_real_distribution pos_dist(-half, half);
    std::uniform_real_distribution yaw_dist(0.0f, DirectX::XM_2PI);
    std::uniform_real_distribution scale_dist(std::min(m_min_scale_, m_max_scale_),
                                                     std::max(m_min_scale_, m_max_scale_));

    SpacingGrid spacing(m_min_spacing_);
    m_instances_.clear();
    m_instances_.reserve(m_tree_count_);
    
    // 間隔や坂で置けない候補もあるので、木の数の30倍まで試す
    const int max_attempts = m_tree_count_ * 30;
    for (int attempt = 0; attempt < max_attempts && std::cmp_less(m_instances_.size(), m_tree_count_); ++attempt)
    {
        const float x = center.x + pos_dist(engine);
        const float z = center.z + pos_dist(engine);
        const float yaw = yaw_dist(engine);
        const float scale = scale_dist(engine);

        const Vector2 p(x, z);
        if (spacing.HasNeighbor(p, m_min_spacing_))
            continue;

        float height = 0.0f;
        if (!TryGetPlacementHeight(x, z, height))
            continue;

        spacing.Add(p);
        const Vector3 position(x, height, z);
        CreateTreeCollider(colliders_root->Transform(), static_cast<int>(m_instances_.size()), position, scale);
        m_instances_.push_back({position, scale, Vector2(std::sin(yaw), std::cos(yaw)), Vector2::Zero});
    }

    if (std::cmp_less(m_instances_.size(), m_tree_count_))
    {
        engine::Logger::Warn<TreeGenerator>("Placed %zu / %d trees (not enough space for Min Spacing).",
                                            m_instances_.size(), m_tree_count_);
    }
}

bool TreeGenerator::UploadInstances() const
{
    const auto renderer = m_tree_renderer_.CastedLock();
    if (renderer == nullptr)
    {
        engine::Logger::Warn<TreeGenerator>("Tree Renderer is not set. Trees will have colliders only.");
        return true;
    }

    const std::vector empty_instances(1, TreeInstance{});
    const auto& instances = m_instances_.empty() ? empty_instances : m_instances_;

    for (const auto& material_ptr : renderer->shared_materials)
    {
        const auto material = material_ptr.CastedLock();
        if (material == nullptr || material->shared_material_block == nullptr ||
            material->shared_material_block->GetStructuredBufferData("tree_instances") == nullptr)
            return false;
    }

    for (const auto& material_ptr : renderer->shared_materials)
    {
        material_ptr.CastedLock()->SetBuffer("tree_instances", instances.data(), sizeof(TreeInstance),
                                             instances.size());
    }
    renderer->SetInstanceCount(static_cast<uint32_t>(instances.size()));
    return true;
}

void TreeGenerator::OnInspectorGui()
{
    engine::Gui::PropertyField("Terrain", m_terrain_);
    engine::Gui::PropertyField("Tree Renderer", m_tree_renderer_);
    engine::Gui::PropertyField("Clear Target", m_clear_target_);
    engine::Gui::PropertyField("Tree Count", m_tree_count_);
    engine::Gui::PropertyField("Seed", m_seed_);
    engine::Gui::PropertyField("Min Spacing", m_min_spacing_);
    engine::Gui::PropertyField("Edge Margin", m_edge_margin_);
    engine::Gui::PropertyField("Clear Radius", m_clear_radius_);
    engine::Gui::PropertyField("Area Size (No Terrain)", m_area_size_);
    engine::Gui::PropertyField("Flat Only", m_flat_only_);
    engine::Gui::PropertyField("Min Scale", m_min_scale_);
    engine::Gui::PropertyField("Max Scale", m_max_scale_);
    engine::Gui::PropertyField("Collider Radius", m_collider_radius_);
    engine::Gui::PropertyField("Collider Height", m_collider_height_);
}

void TreeGenerator::OnUpdate()
{
    if (!m_is_generated_)
    {
        if (const auto terrain = m_terrain_.CastedLock();
            terrain != nullptr && terrain->GetGridSize() > 0 && terrain->GetGrid().empty())
            return;

        Generate();
    }

    if (!m_is_uploaded_)
        m_is_uploaded_ = UploadInstances();
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::TreeGenerator)
