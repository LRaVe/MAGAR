#include <boost/test/unit_test.hpp>

#include "../../src/client/render/StateRender.h"
#include "../../src/client/render/UIState.h"
#include "../../src/shared/state/GameState.h"

BOOST_AUTO_TEST_CASE(StateRender_constructs_all_layers_and_renders)
{
    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "StateRender test",
        sf::Style::None);
    window.setVisible(false);
    state::GameState initial_state;
    state::GameState next_state;
    render::UIState ui_state;
    render::StateRender state_render(window, initial_state, ui_state);

    BOOST_REQUIRE_EQUAL(state_render.layers.size(), 4u);

    next_state.next_turn();
    state_render.setCurrentState(next_state);
    BOOST_CHECK_EQUAL(state_render.currentState.get_turn(), 1);

    window.clear();
    BOOST_CHECK_NO_THROW(state_render.render());
    window.display();

    state_render.layers.clear();
    window.clear();
    BOOST_CHECK_NO_THROW(state_render.render());
    window.display();
}
