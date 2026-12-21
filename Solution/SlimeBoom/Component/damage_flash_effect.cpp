#include "pch.h"
#include "damage_flash_effect.h"

#include "engine_time.h"
#include "gui.h"
#include "Rendering/material.h"

namespace SlimeBoom
{
void DamageFlashEffect::Clear()
{
    engine::Material::SetGlobalFloat("damage_flash_intensity", 0.0f);
}

void DamageFlashEffect::OnInspectorGui()
{
    engine::Gui::PropertyField("Player", m_player_);
    ImGui::SliderFloat("Max Intensity", &m_max_intensity_, 0.0f, 1.0f);
    ImGui::SliderFloat("Hit Intensity", &m_hit_intensity_, 0.0f, 1.0f);
    ImGui::SliderFloat("Fade Time", &m_fade_time_, 0.05f, 3.0f);
    ImGui::SliderFloat("Vignette Radius", &m_vignette_radius_, 0.0f, 1.0f);
    engine::Gui::PropertyField("Color", m_color_);
    ImGui::Text("Current Intensity: %.3f", m_intensity_);
}

void DamageFlashEffect::OnStart()
{
    if (m_player_.IsNull())
        return;

    m_take_damage_token_ = m_player_->AddOnTakeDamageEvent([this](float) { m_is_damaged_ = true; });
}

void DamageFlashEffect::OnUpdate()
{
    const float dt = engine::Time::Get()->UnscaledDeltaTime();

    // 赤みを弱める。最大の強さからm_fade_time_秒で0になる速さ
    if (m_fade_time_ > 0.0f)
        m_intensity_ -= dt / m_fade_time_;
    m_intensity_ = std::max(m_intensity_, 0.0f);

    if (m_is_damaged_)
    {
        // 当たった瞬間はHit Intensityまで一気に赤くし、当たり続けている間はさらに濃くする
        m_intensity_ = std::min(std::max(m_intensity_ + dt * 4.0f, m_hit_intensity_), 1.0f);
        m_is_damaged_ = false;
    }

    engine::Material::SetGlobalFloat("damage_flash_intensity", m_intensity_ * m_max_intensity_);
    engine::Material::SetGlobalFloat("damage_flash_radius", m_vignette_radius_);
    engine::Material::SetGlobalColor("damage_flash_color", m_color_);
}

void DamageFlashEffect::OnEnabled()
{
    m_is_damaged_ = false;
}

void DamageFlashEffect::OnDisabled()
{
    m_intensity_ = 0.0f;
    Clear();
}

void DamageFlashEffect::OnDestroy()
{
    if (m_take_damage_token_ != 0 && !m_player_.IsNull())
        m_player_->RemoveOnTakeDamageEvent(m_take_damage_token_);
    m_take_damage_token_ = 0;

    Clear();
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::DamageFlashEffect)
