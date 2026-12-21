#include "pch.h"
#include "survival_timer.h"

#include "engine_time.h"
#include "gui.h"

namespace SlimeBoom
{
void SurvivalTimer::OnInspectorGui()
{
    engine::Gui::PropertyField("Text Renderer", m_text_renderer_);
    engine::Gui::PropertyField("UI Data Provider", m_ui_data_provider_);
}

void SurvivalTimer::OnStart()
{
    if (m_ui_data_provider_ == nullptr)
        return;

    m_seconds_ = m_ui_data_provider_->GetClearTime();
}

void SurvivalTimer::OnUpdate()
{
    m_seconds_ = std::max(m_seconds_ - engine::Time::GetDeltaTime(), 0.0f);
    
    if (m_text_renderer_ == nullptr)
        return;

    m_text_renderer_->string = std::format("{:02d}:{:02d}", static_cast<int>(m_seconds_ / kSecondsPerMinute), static_cast<int>(fmod(m_seconds_, kSecondsPerMinute)));
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::SurvivalTimer)