#include "pch.h"
#include "card_data.h"
#include "gui.h"

void SlimeBoom::CardData::OnInspectorGui()
{
    engine::Gui::PropertyField("Icon", icon);
    engine::Gui::PropertyField("Name", name);
    engine::Gui::PropertyField("Description", description);
    engine::Gui::PropertyField("Background", background);
    engine::Gui::PropertyField("Tooltip", tooltip);
}

CEREAL_REGISTER_TYPE(SlimeBoom::CardData)