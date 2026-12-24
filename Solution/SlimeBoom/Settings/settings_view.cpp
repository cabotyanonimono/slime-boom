#include "pch.h"
#include "settings_view.h"

#include "gui.h"

namespace SlimeBoom
{
void SettingsView::SetCenteredText(const engine::AssetPtr<engine::TextRenderer>& text_renderer, const std::string& text)
{
    const auto renderer = text_renderer.CastedLock();
    if (renderer == nullptr)
        return;

    renderer->string = text;
    if (const auto font_data = renderer->font_data.CastedLock())
        renderer->origin = font_data->MeasureString(text) * 0.5f;
}

void SettingsView::OnInspectorGui()
{
    engine::Gui::PropertyField("Volume Down Button", m_volume_down_button_);
    engine::Gui::PropertyField("Volume Up Button", m_volume_up_button_);
    engine::Gui::PropertyField("Screen Size Prev Button", m_screen_size_prev_button_);
    engine::Gui::PropertyField("Screen Size Next Button", m_screen_size_next_button_);
    engine::Gui::PropertyField("Volume Text", m_volume_text_);
    engine::Gui::PropertyField("Screen Size Text", m_screen_size_text_);
}

void SettingsView::AddVolumeEventListener(const std::function<void(int)>& callback) const
{
    m_volume_down_button_->AddEventListener([callback](){ callback(-1); });
    m_volume_up_button_->AddEventListener([callback](){ callback(1); });
}

void SettingsView::AddScreenSizeEventListener(const std::function<void(int)>& callback) const
{
    m_screen_size_prev_button_->AddEventListener([callback](){ callback(-1); });
    m_screen_size_next_button_->AddEventListener([callback](){ callback(1); });
}

void SettingsView::Show(const SettingsModel& model) const
{
    SetCenteredText(m_volume_text_, std::to_string(model.volume) + "%");

    const auto& size = model.screen_size;
    SetCenteredText(m_screen_size_text_, size.is_fullscreen
        ? "フルスクリーン"
        : std::to_string(size.width) + " x " + std::to_string(size.height));
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::SettingsView)
