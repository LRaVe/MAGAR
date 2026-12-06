#include "render/UIState.h"
using namespace render;

#include "render/Button.h"
#include "constant.hpp"

std::array<render::Button, 7> make_action_buttons() {
    std::array<render::Button, 7> buttons{};
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        const bool spell = i >= 4;
        const float x = spell ? SPELL_BUTTON_X : ACTION_BUTTON_X;
        const float y = (spell ? SPELL_BUTTON_Y : ACTION_BUTTON_Y)
        + static_cast<float>(spell ? i - 4 : i) * (BUTTON_HEIGHT + BUTTON_GAP);
        buttons[i] = render::Button({x, y, BUTTON_WIDTH, BUTTON_HEIGHT},ACTION_BUTTON_DEFS[i].label);
    }
    return buttons;

}

std::array<render::Button, 3> make_actor_buttons() {
    std::array<render::Button, 3> buttons{};
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        const float y = ACTOR_BUTTON_Y + static_cast<float>(i) * (BUTTON_HEIGHT + BUTTON_GAP);
        buttons[i] = render::Button({ACTOR_BUTTON_X, y, ACTOR_BUTTON_WIDTH, BUTTON_HEIGHT},ACTOR_LABELS[i]);
    }
    return buttons;

}

UIState::UIState() : action_buttons(make_action_buttons()),actor_buttons(make_actor_buttons()),
    end_turn_button({ACTOR_BUTTON_X, END_TURN_Y, ACTOR_BUTTON_WIDTH, BUTTON_HEIGHT}, "Fin du tour")
{
}

UIState::~UIState() = default;

void UIState::clear_selection() {
    selected_type.reset();
    selected_pawn = nullptr;
    selected_position.reset();
    highlights.clear();
}