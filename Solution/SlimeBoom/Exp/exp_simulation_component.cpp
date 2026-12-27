#include "pch.h"
#include "exp_simulation_component.h"

#include "exp_data.h"
#include "engine_time.h"
#include "gui.h"
#include "../compute_result.h"
#include "../game_time.h"
#include "../Utils/gpu_buffer.h"
#include "Rendering/material.h"

namespace
{
// マップのどこにあっても届く獲得範囲
constexpr float kCollectAllRange = 100000.0f;
}

void SlimeBoom::ExpSimulationComponent::OnStart()
{
    m_exp_buffer_ = GpuBuffer::CreateReadWriteStructured(sizeof(ExpData), kMaxExpBufferSize, "exps");
    m_exp_count_buffer_ = GpuBuffer::CreateReadWriteStructured(sizeof(int), 1, "exp_count");

    engine::Material::SetGlobalBuffer("exps", m_exp_buffer_.GetHandle());
    engine::Material::SetGlobalBuffer("exp_count", m_exp_count_buffer_.GetHandle());
    engine::Material::SetGlobalFloat("acquisition_range", m_acquisition_range_);
    engine::Material::SetGlobalInt("exp_spawn_count", 0);

    // 経験値を描くMeshRendererは、子のGameObjectにある
    const auto renderer = GameObject()->GetComponentInChildren<engine::MeshRenderer>();
    m_exp_bounds_ = std::make_unique<InstanceBounds>(engine::AssetPtr<engine::MeshRenderer>::FromManaged(renderer),
                                                     "exp_bounds.compute",
                                                     renderer != nullptr ? renderer->GetInstanceCount() : 0);
}

void SlimeBoom::ExpSimulationComponent::OnDestroy()
{
    m_exp_bounds_.reset();
}

void SlimeBoom::ExpSimulationComponent::UpdateGlobals()
{
    float range = m_acquisition_range_;
    if (m_collect_delay_ > 0.0f)
    {
        m_collect_delay_ -= engine::Time::GetDeltaTime();
    }
    else if (m_collect_timer_ > 0.0f)
    {
        m_collect_timer_ -= engine::Time::GetDeltaTime();
        range = kCollectAllRange;
    }
    engine::Material::SetGlobalFloat("acquisition_range", range);

    // グローバル値はこのフレームの描画の始めに読まれるので、出現は1回だけ実行される
    engine::Material::SetGlobalVector3("exp_spawn_position", m_spawn_position_);
    engine::Material::SetGlobalFloat("exp_spawn_radius", m_spawn_radius_);
    engine::Material::SetGlobalInt("exp_spawn_count", m_spawn_count_);
    m_spawn_count_ = 0;
}

void SlimeBoom::ExpSimulationComponent::OnInspectorGui()
{
    engine::Gui::PropertyField("Exp Update", m_exp_update_);
    engine::Gui::PropertyField("Compute Result", m_compute_result_);
    if (engine::Gui::PropertyField("Acquisition Range", m_acquisition_range_))
        SetAcquisitionRange(m_acquisition_range_);
}

void SlimeBoom::ExpSimulationComponent::OnUpdate()
{
    if (!GameTime::IsGameStopped())
    {
        UpdateGlobals();
        m_exp_update_->Execute();
    }

    auto exp_count = *static_cast<int*>(m_compute_result_->GetValue("exp"));
    m_delta_exp_count_ = exp_count - m_exp_count_;
    m_exp_count_ = exp_count;
}

int SlimeBoom::ExpSimulationComponent::GetDeltaExpCount() const
{
    return m_delta_exp_count_;
}

int SlimeBoom::ExpSimulationComponent::GetExpCount() const
{
    return m_exp_count_;
}

float SlimeBoom::ExpSimulationComponent::GetAcquisitionRange() const
{
    return m_acquisition_range_;
}

void SlimeBoom::ExpSimulationComponent::SetAcquisitionRange(const float range)
{
    m_acquisition_range_ = range;
    engine::Material::SetGlobalFloat("acquisition_range", m_acquisition_range_);
}

void SlimeBoom::ExpSimulationComponent::CollectAll(const float delay, const float duration)
{
    m_collect_delay_ = delay;
    m_collect_timer_ = duration;
}

void SlimeBoom::ExpSimulationComponent::SpawnExp(const Vector3& position, const float radius, const int count)
{
    m_spawn_position_ = position;
    m_spawn_radius_ = radius;
    m_spawn_count_ = count;
}

CEREAL_REGISTER_TYPE(SlimeBoom::ExpSimulationComponent)
