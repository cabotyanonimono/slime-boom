#include "pch.h"
#include "level_up_screen_manager.h"

#include "engine.h"
#include "engine_time.h"
#include "gui.h"

engine::Task SlimeBoom::LevelUpScreenManager::ScreenStart() const
{
    if (const auto sound = m_level_up_sound_.CastedLock())
        sound->Play();

    engine::Input::SetMouseMode(engine::kMouseMode::kNormal);
    m_card_controller_->GenerateRandomCards();
    m_level_up_ui_object_->SetActive(true);
    // 文字はどのImageよりも手前に描かれ、暗くしてもカードの上に透けて見えるので、透明にして隠す
    m_timer_text_->color.w = 0.0f;
    m_hp_text_->color.w = 0.0f;
    m_level_text_->color.w = 0.0f;
    // STATUS欄の後ろに重なって見えるので隠す
    if (const auto panel = m_controls_panel_.CastedLock())
        panel->SetActive(false);

    engine::Time::Get()->TimeScale(0.0f);
    
    co_await DelayButtonEnable();

    co_return;
}

engine::Task SlimeBoom::LevelUpScreenManager::ScreenEnd() const
{
    co_await engine::WaitForNextFrame();

    for (const auto& button : m_buttons_)
        button->GameObject()->SetActive(false);
    
    engine::Input::SetMouseMode(engine::kMouseMode::kLocked);
    engine::Time::Get()->TimeScale(1.0f);
    m_level_up_ui_object_->SetActive(false);
    m_timer_text_->color.w = 1.0f;
    m_hp_text_->color.w = 1.0f;
    m_level_text_->color.w = 1.0f;
    if (const auto panel = m_controls_panel_.CastedLock())
        panel->SetActive(true);

    co_return;
}

engine::Task SlimeBoom::LevelUpScreenManager::DelayButtonEnable() const
{
    co_await engine::WaitForSeconds(m_button_enable_delay_, true);
    for (auto& button : m_buttons_)
        button->GameObject()->SetActive(true);

    co_return;
}

void SlimeBoom::LevelUpScreenManager::OnInspectorGui()
{
    engine::Gui::PropertyField("Button Enable Delay", m_button_enable_delay_);
    engine::Gui::PropertyField("Card Controller", m_card_controller_);
    engine::Gui::PropertyField("Level Up UI", m_level_up_ui_object_);
    engine::Gui::PropertyField("Level Up Controller", m_level_up_controller_);
    engine::Gui::PropertyField("Timer Text", m_timer_text_);
    engine::Gui::PropertyField("Hp Text", m_hp_text_);
    engine::Gui::PropertyField("Level Text", m_level_text_);
    engine::Gui::PropertyField("Level Up Sound", m_level_up_sound_);
    engine::Gui::PropertyField("Controls Panel", m_controls_panel_);

    if (ImGui::CollapsingHeader("Level Card Button"))
    {
        for (auto& button : m_buttons_)
        {
            ImGui::PushID(&button);
            engine::Gui::PropertyField("Button", button);
            ImGui::PopID();
        }
    }
}

void SlimeBoom::LevelUpScreenManager::OnStart()
{
    m_level_up_controller_->AddOnLevelUpListener([this](int) { engine::Engine::coroutine.Start(ScreenStart()); });

    for (const auto& button : m_buttons_)
    {
        button->AddEventListener([this]()
        {
            engine::Engine::coroutine.Start(ScreenEnd());
        });
    }
}

CEREAL_REGISTER_TYPE(SlimeBoom::LevelUpScreenManager)
