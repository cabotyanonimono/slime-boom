#include "pch.h"
#include "title_slime_crowd.h"

#include <random>

#include "engine_time.h"
#include "gui.h"
#include "../Slime/slime_types.h"
#include "../Utils/gpu_buffer.h"
#include "../Utils/math_util.h"
#include "../Utils/random.h"
#include "Rendering/material.h"

namespace SlimeBoom
{
void TitleSlimeCrowd::Place()
{
    if (m_slime_renderer_ == nullptr || m_camera_ == nullptr || m_target_ == nullptr)
    {
        engine::Logger::Warn<TitleSlimeCrowd>("Slime Renderer, Camera or Target is not set.");
        return;
    }

    const auto terrain = m_terrain_.CastedLock();
    const Vector3 camera_pos = m_camera_->Position();
    const Vector3 forward = m_camera_->Forward();
    const Vector3 right = m_camera_->Right();
    const Vector3 target_pos = m_target_->Position();
    const auto types = SlimeTypes::CreateDefaultDefinitions();

    m_slimes_.clear();
    m_hops_.clear();

    // 間隔が足りず置けない候補もあるので、数の20倍まで試す
    const int max_attempts = m_slime_count_ * 20;
    for (int i = 0; i < max_attempts && std::cmp_less(m_slimes_.size(), m_slime_count_); ++i)
    {
        // 奥ほど横に広いので、奥に多めに置いて密度をそろえる
        const float distance = std::lerp(m_min_distance_, m_max_distance_, std::pow(Random(0.0f, 1.0f), 0.7f));
        const float side_ratio = (Random(0.0f, 1.0f) * 2.0f - 1.0f) * m_spread_;
        // 種類の比率は 青:白:紫 = 7:2:1
        const float type_seed = Random(0.0f, 1.0f);
        const int type = type_seed < 0.7f ? 0 : type_seed < 0.9f ? 1 : 2;
        const float speed = std::lerp(3.0f, 5.0f, Random(0.0f, 1.0f));
        const float phase = Random(0.0f, 1.0f) * DirectX::XM_PI;

        if (distance < m_menu_clear_distance_ && side_ratio > m_menu_clear_side_.x && side_ratio < m_menu_clear_side_.y)
            continue;

        Vector3 position = camera_pos + forward * distance + right * (side_ratio * distance);
        position.y = terrain != nullptr ? terrain->SampleWorldHeight(position.x, position.z) : target_pos.y;

        Vector3 to_target = target_pos - position;
        to_target.y = 0.0f;
        if (to_target.Length() < m_target_clear_radius_)
            continue;

        const bool overlaps = std::ranges::any_of(m_slimes_, [&](const SlimeData& other) {
            return Vector2(other.position.x - position.x, other.position.z - position.z).Length() < m_spacing_;
        });
        if (overlaps)
            continue;

        to_target.Normalize();
        SlimeData slime{};
        slime.position = position;
        slime.scale = Vector3::One;
        slime.velocity = to_target; // シェーダーは速度の向きを正面にする
        slime.hp = 1;
        slime.slime_type = type;
        m_slimes_.push_back(slime);
        m_hops_.push_back({position.y, speed, phase});
    }
    if (m_slimes_.empty())
    {
        m_slime_renderer_->SetInstanceCount(0);
        return;
    }

    std::vector<SlimeTypeParams> params;
    for (const auto& definition : types)
        params.push_back(definition.params);
    m_slime_type_params_buffer_ = GpuBuffer::CreateUploadStructured(
        sizeof(SlimeTypeParams), static_cast<uint32_t>(params.size()), "title_slime_type_params");
    m_slime_type_params_buffer_.Update(params.data(), sizeof(SlimeTypeParams) * params.size());
    engine::Material::SetGlobalBuffer("slime_type_params", m_slime_type_params_buffer_.GetHandle());

    m_slime_buffer_ = GpuBuffer::CreateUploadStructured(
        sizeof(SlimeData), static_cast<uint32_t>(m_slimes_.size()), "title_slimes");
    engine::Material::SetGlobalBuffer("slimes", m_slime_buffer_.GetHandle());

    // スライムはカメラとプレイヤーの間にいると透ける。ここでは透けさせないので、プレイヤーの位置をカメラのすぐ前にする
    engine::Material::SetGlobalVector3("player_pos", camera_pos + forward * 0.01f);

    m_slime_renderer_->SetInstanceCount(static_cast<uint32_t>(m_slimes_.size()));
}

void TitleSlimeCrowd::OnInspectorGui()
{
    engine::Gui::PropertyField("Slime Renderer", m_slime_renderer_);
    engine::Gui::PropertyField("Camera", m_camera_);
    engine::Gui::PropertyField("Target", m_target_);
    engine::Gui::PropertyField("Terrain", m_terrain_);
    engine::Gui::PropertyField("Slime Count", m_slime_count_);
    engine::Gui::PropertyField("Seed", m_seed_);
    engine::Gui::PropertyField("Min Distance", m_min_distance_);
    engine::Gui::PropertyField("Max Distance", m_max_distance_);
    engine::Gui::PropertyField("Spread", m_spread_);
    engine::Gui::PropertyField("Spacing", m_spacing_);
    engine::Gui::PropertyField("Target Clear Radius", m_target_clear_radius_);
    engine::Gui::PropertyField("Hop Height", m_hop_height_);
    engine::Gui::PropertyField("Menu Clear Distance", m_menu_clear_distance_);
    engine::Gui::PropertyField("Menu Clear Side", m_menu_clear_side_);

    if (ImGui::Button("Place Again"))
        m_is_placed_ = false;
}

void TitleSlimeCrowd::OnUpdate()
{
    if (!m_is_placed_)
    {
        if (const auto terrain = m_terrain_.CastedLock(); terrain != nullptr && terrain->GetGrid().empty())
            return;

        m_is_placed_ = true;
        Place();
    }
    if (m_slimes_.empty())
        return;

    m_time_ += engine::Time::GetDeltaTime();
    for (size_t i = 0; i < m_slimes_.size(); ++i)
    {
        const auto& hop = m_hops_[i];
        m_slimes_[i].position.y = hop.ground_y + std::abs(std::sin(m_time_ * hop.speed + hop.phase)) * m_hop_height_;
    }
    m_slime_buffer_.Update(m_slimes_.data(), sizeof(SlimeData) * m_slimes_.size());
}

void TitleSlimeCrowd::OnDestroy()
{
    m_slime_buffer_.Reset();
    m_slime_type_params_buffer_.Reset();
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::TitleSlimeCrowd)
