#include "pch.h"
#include "treasure_chest_spawner.h"

#include "engine_time.h"
#include "game_object.h"
#include "gui.h"
#include "input.h"
#include "../game_time.h"
#include "../Sound/sound_manager_component.h"
#include "../Utils/gpu_buffer.h"
#include "../Utils/random.h"
#include "Components/camera_component.h"
#include "Components/text_renderer.h"
#include "Physics/box_collider.h"
#include "Physics/rigidbody_component.h"
#include "Rendering/crs_bridge.h"

namespace SlimeBoom
{
namespace
{
constexpr auto kCollidersName = "TreasureChestColliders";
constexpr auto kPromptText = "[E] OPEN";
constexpr float kPromptScale = 0.5f;

// 出たものの表示。プレイヤーの頭上から、時間とともに上がって消える
constexpr float kRewardDuration = 2.0f;
constexpr float kRewardScale = 0.8f;
constexpr float kRewardHeight = 8.0f;
constexpr float kRewardRise = 1.5f;

// モデル(スケール1)の寸法。Resources/TreasureChest/treasure_chest.fbx と合わせること
const Vector3 kColliderExtents(0.53f, 0.43f, 0.38f);
constexpr float kPromptHeight = 1.15f;

constexpr float kOpenDuration = 0.5f;
constexpr float kOpenAngle = 1.9f;
// 宝箱の足元が平らかどうかを調べる半径(スケール1のとき)
constexpr float kFlatCheckRadius = 1.2f;
constexpr float kExpSpawnRadius = 7.0f;
constexpr float kTreeClearance = 5.0f;
constexpr float kBoundsExtent = 100000.0f;

// 少し行き過ぎてから戻る、フタが勢いよく開く動き
float EaseOutBack(const float t)
{
    constexpr float overshoot = 1.7f;
    const float u = t - 1.0f;
    return 1.0f + (overshoot + 1.0f) * u * u * u + overshoot * u * u;
}
}

bool TreasureChestSpawner::TryGetPlacementHeight(const float x, const float z, float& height) const
{
    const Vector2 p(x, z);
    if (const auto player = m_player_transform_.CastedLock())
    {
        const auto t = player->Position();
        if ((p - Vector2(t.x, t.z)).Length() < m_clear_radius_)
            return false;
    }

    const bool is_too_close = std::ranges::any_of(m_chests_, [&](const Chest& other) {
        return (p - Vector2(other.position.x, other.position.z)).Length() < m_min_spacing_;
    });
    if (is_too_close)
        return false;

    if (const auto trees = m_tree_generator_.CastedLock())
    {
        const bool hits_tree = std::ranges::any_of(trees->GetInstances(), [&](const TreeInstance& tree) {
            return (p - Vector2(tree.position.x, tree.position.z)).Length() < tree.scale + kTreeClearance;
        });
        if (hits_tree)
            return false;
    }

    const auto terrain = m_terrain_.CastedLock();
    height = terrain->SampleWorldHeight(x, z);

    // 坂や段差にかかる場所には置かない
    const float r = m_scale_ * kFlatCheckRadius;
    for (const auto& offset : {Vector2(r, r), Vector2(-r, r), Vector2(r, -r), Vector2(-r, -r)})
    {
        if (std::abs(terrain->SampleWorldHeight(x + offset.x, z + offset.y) - height) > 0.01f)
            return false;
    }
    return true;
}

void TreasureChestSpawner::Generate()
{
    const auto terrain = m_terrain_.CastedLock();
    const Vector3 center = terrain->GameObject()->Transform()->Position();
    const float half = static_cast<float>(terrain->GetGridSize()) * terrain->GetCellSize() * 0.5f;
    Vector2 min(center.x - half, center.z - half);
    Vector2 max(center.x + half, center.z + half);
    if (const auto map_size = m_map_size_.CastedLock())
    {
        min = Vector2::Max(min, Vector2(map_size->GetMin().x, map_size->GetMin().z));
        max = Vector2::Min(max, Vector2(map_size->GetMax().x, map_size->GetMax().z));
    }
    min += Vector2(m_edge_margin_, m_edge_margin_);
    max -= Vector2(m_edge_margin_, m_edge_margin_);
    if (min.x >= max.x || min.y >= max.y)
        return;

    // 間隔や坂で置けない候補もあるので、宝箱の数の50倍まで試す
    const int max_attempts = m_chest_count_ * 50;
    for (int i = 0; i < max_attempts && std::cmp_less(m_chests_.size(), m_chest_count_); ++i)
    {
        const float x = Random(min.x, max.x);
        const float z = Random(min.y, max.y);
        float height = 0.0f;
        if (!TryGetPlacementHeight(x, z, height))
            continue;

        Chest chest;
        chest.position = Vector3(x, height, z);
        chest.yaw = Random(0.0f, DirectX::XM_2PI);
        m_chests_.push_back(chest);
    }

    if (std::cmp_less(m_chests_.size(), m_chest_count_))
    {
        engine::Logger::Warn<TreasureChestSpawner>("Placed %zu / %d chests (not enough space).",
                                                   m_chests_.size(), m_chest_count_);
    }

    CreateColliders();
}

void TreasureChestSpawner::CreateColliders()
{
    const auto transform = GameObject()->Transform();

    // エディターでは再生前に作ったものがシーンに残ることがある。配置は毎回変わるので、古いものは消す
    for (int i = transform->ChildCount() - 1; i >= 0; --i)
    {
        const auto child = transform->GetChild(i)->GameObject();
        if (child->Name() == kCollidersName)
            Destroy(child);
    }

    // Rigidbodyは親に1つだけ付ける(理由はTreeGeneratorと同じ)
    const auto root = Instantiate<engine::GameObject>(kCollidersName);
    root->Transform()->SetParent(transform);
    root->Transform()->SetPosition(Vector3::Zero);
    root->AddComponent<engine::RigidbodyComponent>();

    const Vector3 extents = kColliderExtents * m_scale_;
    for (const auto& chest : m_chests_)
    {
        const auto object = Instantiate<engine::GameObject>("TreasureChest");
        object->Transform()->SetParent(root->Transform());
        // 親があるときのSetPositionAndRotationは位置が0になるので、別々に設定する
        object->Transform()->SetPosition(chest.position + Vector3(0.0f, extents.y, 0.0f));
        object->Transform()->SetRotation(Quaternion::CreateFromAxisAngle(Vector3::Up, chest.yaw));
        object->AddComponent<engine::BoxCollider>()->SetExtents(extents);
    }
}

void TreasureChestSpawner::CreateRenderResources()
{
    if (m_chests_.empty())
        return;

    m_instance_buffer_ = GpuBuffer::CreateUploadStructured(
        sizeof(TreasureChestInstance), static_cast<uint32_t>(m_chests_.size()), "chest_instances");

    const auto create_material = [this](const std::string& name, const int is_lid) {
        const auto material = engine::Material::Create("TreasureChest/treasure_chest.hlsl", name);
        material->SetTexture("albedo_texture", m_texture_);
        material->SetBuffer("chest_instances", m_instance_buffer_.GetHandle());
        material->SetInt("is_lid", is_lid);
        return engine::AssetPtr<engine::Material>::FromInstance(material);
    };
    m_body_.material = create_material("TreasureChestBody", 0);
    m_lid_.material = create_material("TreasureChestLid", 1);
}

TreasureChestSpawner::Chest* TreasureChestSpawner::FindInteractable()
{
    const auto player = m_player_transform_.CastedLock();
    if (player == nullptr || m_player_data_->GetHp() <= 0.0f)
        return nullptr;

    const Vector3 player_pos = player->Position();
    Chest* nearest = nullptr;
    float nearest_distance = m_interact_range_;
    for (auto& chest : m_chests_)
    {
        if (chest.is_opened)
            continue;

        const float distance = Vector3::Distance(chest.position, player_pos);
        if (distance > nearest_distance)
            continue;

        nearest = &chest;
        nearest_distance = distance;
    }
    return nearest;
}

void TreasureChestSpawner::Open(Chest& chest)
{
    chest.is_opened = true;
    SoundManagerComponent::Play(kSoundTypes::kGetExpMany);

    const float hp = m_player_data_->GetHp();
    const float max_hp = m_player_data_->GetMaxHp();
    const float healed_hp = std::min(hp + max_hp * m_heal_ratio_, max_hp);
    const auto heal_amount = std::lround(healed_hp - hp);
    // HPが満タンなどで回復できないときは、回復を抽選から外す
    const Reward reward_end = heal_amount > 0 ? Reward::kCount : Reward::kHeal;

    m_reward_time_ = 0.0f;
    switch (static_cast<Reward>(Random(0, static_cast<int>(reward_end) - 1)))
    {
    case Reward::kExp:
        m_exp_simulation_->SpawnExp(chest.position, kExpSpawnRadius, m_exp_count_);
        m_reward_text_ = "EXP +" + std::to_string(m_exp_count_);
        m_reward_color_ = Color(0.4f, 0.95f, 1.0f, 1.0f);
        break;
    case Reward::kCollectAll:
        // フタが開き切ってから回収を始める
        m_exp_simulation_->CollectAll(kOpenDuration, m_collect_duration_);
        m_reward_text_ = "COLLECT ALL EXP";
        m_reward_color_ = Color(1.0f, 0.85f, 0.3f, 1.0f);
        break;
    default:
        m_player_data_->SetHp(healed_hp);
        m_reward_text_ = "HP +" + std::to_string(heal_amount);
        m_reward_color_ = Color(0.45f, 1.0f, 0.45f, 1.0f);
        break;
    }
}

void TreasureChestSpawner::DrawWorldText(const Vector3& position, const std::string& text, const Color& color,
                                         const float scale) const
{
    const auto camera = engine::CameraComponent::Main();
    const auto font = m_font_.CastedLock();
    if (camera == nullptr || font == nullptr)
        return;

    const auto camera_transform = camera->GameObject()->Transform();
    if ((position - camera_transform->Position()).Dot(camera_transform->Forward()) <= 0.0f)
        return;

    const Vector2 screen_pos = camera->WorldPosToScreenPos(position);
    const Vector2 origin = font->MeasureString(text) * 0.5f;
    // 画面サイズを変えても、画面に対する文字の大きさが変わらないようにする
    const Vector2 screen_scale = engine::TextRenderer::ScreenScale();
    const float text_scale = scale * std::min(screen_scale.x, screen_scale.y);
    // 地面や空に重なっても読めるように、影を付ける
    engine::CrsBridge::AddUiText(font, screen_pos + Vector2(2.0f, 2.0f), text, Color(0, 0, 0, color.w), origin, text_scale);
    engine::CrsBridge::AddUiText(font, screen_pos, text, color, origin, text_scale);
}

void TreasureChestSpawner::DrawPrompt(const Chest& chest) const
{
    DrawWorldText(chest.position + Vector3(0.0f, kPromptHeight * m_scale_, 0.0f), kPromptText,
                  Color(1.0f, 0.9f, 0.4f, 1.0f), kPromptScale);
}

void TreasureChestSpawner::DrawReward() const
{
    const auto player = m_player_transform_.CastedLock();
    if (player == nullptr || m_reward_text_.empty() || m_reward_time_ >= kRewardDuration)
        return;

    // 宝箱に背を向けて開けても見えるように、プレイヤーの頭上に出す
    const float ratio = m_reward_time_ / kRewardDuration;
    const float height = kRewardHeight + kRewardRise * ratio;
    Color color = m_reward_color_;
    // 後半で薄くして消す
    color.w = std::min((1.0f - ratio) * 2.0f, 1.0f);
    DrawWorldText(player->Position() + Vector3(0.0f, height, 0.0f), m_reward_text_, color, kRewardScale);
}

void TreasureChestSpawner::SubmitPart(Part& part, const engine::AssetPtr<engine::Mesh>& mesh) const
{
    const auto shared_mesh = mesh.CastedLock();
    if (shared_mesh == nullptr)
        return;

    // 宝箱はマップ中にあるので、カリングされないようにマップを覆う大きさにする
    const DirectX::BoundingBox bounds({0.0f, 0.0f, 0.0f}, {kBoundsExtent, kBoundsExtent, kBoundsExtent});
    engine::CrsBridge::SubmitMeshRenderer(part.renderer_id, shared_mesh, {part.material}, Matrix::Identity, bounds,
                                          {}, {}, true, 1, static_cast<uint32_t>(m_chests_.size()));
}

void TreasureChestSpawner::SubmitRenderers()
{
    if (m_chests_.empty())
        return;

    std::vector<TreasureChestInstance> instances;
    instances.reserve(m_chests_.size());
    for (const auto& chest : m_chests_)
    {
        const float open_ratio = EaseOutBack(std::min(chest.open_time / kOpenDuration, 1.0f));
        instances.push_back({chest.position, m_scale_, Vector2(std::sin(chest.yaw), std::cos(chest.yaw)),
                             -kOpenAngle * open_ratio, 0.0f});
    }
    m_instance_buffer_.Update(instances.data(), sizeof(TreasureChestInstance) * instances.size());

    SubmitPart(m_body_, m_body_mesh_);
    SubmitPart(m_lid_, m_lid_mesh_);
}

void TreasureChestSpawner::RemoveRenderers()
{
    engine::CrsBridge::RemoveMeshRenderer(m_body_.renderer_id);
    engine::CrsBridge::RemoveMeshRenderer(m_lid_.renderer_id);
}

void TreasureChestSpawner::OnInspectorGui()
{
    engine::Gui::PropertyField("Terrain", m_terrain_);
    engine::Gui::PropertyField("Map Size", m_map_size_);
    engine::Gui::PropertyField("Tree Generator", m_tree_generator_);
    engine::Gui::PropertyField("Player Transform", m_player_transform_);
    engine::Gui::PropertyField("Player Data", m_player_data_);
    engine::Gui::PropertyField("Exp Simulation", m_exp_simulation_);
    engine::Gui::PropertyField("Body Mesh", m_body_mesh_);
    engine::Gui::PropertyField("Lid Mesh", m_lid_mesh_);
    engine::Gui::PropertyField("Texture", m_texture_);
    engine::Gui::PropertyField("Font", m_font_);
    engine::Gui::PropertyField("Chest Count", m_chest_count_);
    engine::Gui::PropertyField("Min Spacing", m_min_spacing_);
    engine::Gui::PropertyField("Edge Margin", m_edge_margin_);
    engine::Gui::PropertyField("Clear Radius", m_clear_radius_);
    engine::Gui::PropertyField("Scale", m_scale_);
    engine::Gui::PropertyField("Interact Range", m_interact_range_);
    engine::Gui::PropertyField("Heal Ratio", m_heal_ratio_);
    engine::Gui::PropertyField("Exp Count", m_exp_count_);
    engine::Gui::PropertyField("Collect Duration", m_collect_duration_);
}

void TreasureChestSpawner::OnUpdate()
{
    if (!m_is_generated_)
    {
        const auto terrain = m_terrain_.CastedLock();
        if (terrain == nullptr || terrain->GetGrid().empty())
            return;
        // 木の位置が決まってから、木を避けて置く
        if (const auto trees = m_tree_generator_.CastedLock(); trees != nullptr && !trees->IsGenerated())
            return;

        m_is_generated_ = true;
        Generate();
        CreateRenderResources();
    }

    if (!GameTime::IsGameStopped())
    {
        for (auto& chest : m_chests_)
        {
            if (chest.is_opened)
                chest.open_time += engine::Time::GetDeltaTime();
        }

        if (const auto chest = FindInteractable())
        {
            if (engine::Input::GetKeyDown(DirectX::Keyboard::E))
                Open(*chest);
            else
                DrawPrompt(*chest);
        }

        DrawReward();
        m_reward_time_ += engine::Time::GetDeltaTime();
    }

    SubmitRenderers();
}

void TreasureChestSpawner::OnDisabled()
{
    RemoveRenderers();
}

void TreasureChestSpawner::OnDestroy()
{
    RemoveRenderers();
    m_instance_buffer_.Reset();
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::TreasureChestSpawner)
