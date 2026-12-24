#include "pch.h"
#include "settings_presenter.h"

#include "gui.h"

namespace SlimeBoom
{
void SettingsPresenter::ChangeVolume(const int direction)
{
    const int volume = std::clamp(m_model_.volume + direction * kVolumeStep, 0, SettingsModel::kMaxVolume);
    if (volume == m_model_.volume)
        return;

    m_model_.volume = volume;
    m_model_.ApplyVolume();
    m_model_.Save();
    m_view_->Show(m_model_);
}

void SettingsPresenter::ChangeScreenSize(const int direction)
{
    const auto sizes = SettingsModel::AvailableScreenSizes();
    const int last = static_cast<int>(sizes.size()) - 1;
    const auto current = std::ranges::find(sizes, m_model_.screen_size);
    // 別のモニターに移して選べなくなっていたら、最後の全画面から数える
    const int index = current != sizes.end() ? static_cast<int>(current - sizes.begin()) : last;
    const int next = std::clamp(index + direction, 0, last);
    if (sizes[next] == m_model_.screen_size)
        return;

    m_model_.screen_size = sizes[next];
    m_model_.ApplyScreenSize();
    m_model_.Save();
    m_view_->Show(m_model_);
}

void SettingsPresenter::OnInspectorGui()
{
    engine::Gui::PropertyField("View", m_view_);
}

void SettingsPresenter::OnStart()
{
    m_model_ = SettingsModel::Load();
    m_view_->Show(m_model_);
    m_view_->AddVolumeEventListener([this](const int direction){ ChangeVolume(direction); });
    m_view_->AddScreenSizeEventListener([this](const int direction){ ChangeScreenSize(direction); });
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::SettingsPresenter)
