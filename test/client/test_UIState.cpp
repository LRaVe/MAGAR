#include <boost/test/unit_test.hpp>

#include "../../src/client/render/UIState.h"
#include "../../src/client/render/constant.hpp"
#include "../../src/shared/state/GameState.h"

BOOST_AUTO_TEST_CASE(UIState_initializes_buttons_from_layout_definitions)
{
    render::UIState ui_state;

    BOOST_REQUIRE_EQUAL(ui_state.action_buttons.size(), 8u);
    for (std::size_t i = 0; i < ui_state.action_buttons.size(); ++i) {
        const auto& button = ui_state.action_buttons[i];
        const bool spell = i >= 5;
        const float expected_x = spell
            ? render::SPELL_BUTTON_X
            : render::ACTION_BUTTON_X;
        const float expected_y =
            (spell ? render::SPELL_BUTTON_Y : render::ACTION_BUTTON_Y)
            + static_cast<float>(spell ? i - 5 : i)
                * (render::BUTTON_HEIGHT + render::BUTTON_GAP);

        BOOST_CHECK_EQUAL(button.bounds.left, expected_x);
        BOOST_CHECK_EQUAL(button.bounds.top, expected_y);
        BOOST_CHECK_EQUAL(button.bounds.width, render::BUTTON_WIDTH);
        BOOST_CHECK_EQUAL(button.bounds.height, render::BUTTON_HEIGHT);
        BOOST_CHECK_EQUAL(button.label, render::ACTION_BUTTON_DEFS[i].label);
        BOOST_CHECK(!button.available);
        BOOST_CHECK(!button.selected);
    }

    BOOST_REQUIRE_EQUAL(ui_state.actor_buttons.size(), 3u);
    for (std::size_t i = 0; i < ui_state.actor_buttons.size(); ++i) {
        const auto& button = ui_state.actor_buttons[i];
        BOOST_CHECK_EQUAL(button.bounds.left, render::ACTOR_BUTTON_X);
        BOOST_CHECK_EQUAL(
            button.bounds.top,
            render::ACTOR_BUTTON_Y
                + static_cast<float>(i)
                    * (render::BUTTON_HEIGHT + render::BUTTON_GAP));
        BOOST_CHECK_EQUAL(button.bounds.width, render::ACTOR_BUTTON_WIDTH);
        BOOST_CHECK_EQUAL(button.bounds.height, render::BUTTON_HEIGHT);
        BOOST_CHECK_EQUAL(button.label, render::ACTOR_LABELS[i]);
        BOOST_CHECK(!button.available);
        BOOST_CHECK(!button.selected);
    }

    BOOST_CHECK_EQUAL(
        ui_state.end_turn_button.bounds.left,
        render::ACTOR_BUTTON_X);
    BOOST_CHECK_EQUAL(
        ui_state.end_turn_button.bounds.top,
        render::END_TURN_Y);
    BOOST_CHECK_EQUAL(
        ui_state.end_turn_button.bounds.width,
        render::ACTOR_BUTTON_WIDTH);
    BOOST_CHECK_EQUAL(
        ui_state.end_turn_button.bounds.height,
        render::BUTTON_HEIGHT);
    BOOST_CHECK_EQUAL(ui_state.end_turn_button.label, "Fin du tour");
    BOOST_CHECK(!ui_state.end_turn_button.available);
    BOOST_CHECK(!ui_state.end_turn_button.selected);

    BOOST_CHECK(ui_state.highlights.empty());
    BOOST_CHECK(ui_state.message.empty());
    BOOST_CHECK(!ui_state.selected_type);
    BOOST_CHECK(!ui_state.selected_position);
    BOOST_CHECK(ui_state.selected_pawn == nullptr);
    BOOST_CHECK(ui_state.selected_actions.empty());
}

BOOST_AUTO_TEST_CASE(UIState_clear_selection_resets_only_selection_data)
{
    render::UIState ui_state;
    state::GameState game_state;
    ui_state.selected_type = render::ActionType::Move;
    ui_state.selected_pawn = &game_state.get_current_player().get_warrior();
    ui_state.selected_position = sf::Vector2f(12.f, 34.f);
    ui_state.highlights.emplace_back(
        sf::Vector2f(56.f, 78.f), true, render::MoveHighlight);
    ui_state.message = "Selection";
    ui_state.action_buttons[0].available = true;
    ui_state.action_buttons[0].selected = true;

    ui_state.clear_selection();

    BOOST_CHECK(!ui_state.selected_type);
    BOOST_CHECK(ui_state.selected_pawn == nullptr);
    BOOST_CHECK(!ui_state.selected_position);
    BOOST_CHECK(ui_state.highlights.empty());
    BOOST_CHECK_EQUAL(ui_state.message, "Selection");
    BOOST_CHECK(ui_state.action_buttons[0].available);
    BOOST_CHECK(ui_state.action_buttons[0].selected);

    ui_state.clear_selection();
    BOOST_CHECK(!ui_state.selected_type);
    BOOST_CHECK(ui_state.selected_pawn == nullptr);
    BOOST_CHECK(!ui_state.selected_position);
    BOOST_CHECK(ui_state.highlights.empty());
}