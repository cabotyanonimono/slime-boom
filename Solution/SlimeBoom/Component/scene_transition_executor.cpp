#include "pch.h"
#include "scene_transition_executor.h"

#include "gui.h"
#include "stage_selection.h"

namespace SlimeBoom
{
void SceneTransitionExecutor::OnInspectorGui()
{
    engine::Gui::PropertyField("Scene Transition", m_scene_transition_controller_);
}

void SceneTransitionExecutor::OnAwake()
{
    if (const auto scene_transition = m_scene_transition_controller_.CastedLock())
    {
        // リトライ時に、選んだ難易度のゲームシーンへ戻す。
        scene_transition->SetScenePath(StageSelection::GetScenePath());
        scene_transition->Execute();
    }
}
}

CEREAL_REGISTER_TYPE(SlimeBoom::SceneTransitionExecutor);