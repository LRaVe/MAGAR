#include <boost/test/unit_test.hpp>
#include "../../src/client/render/StateRender.h"
#include "../../src/shared/state/GameState.h"

BOOST_AUTO_TEST_CASE(TestStaticAssert)
{
    BOOST_CHECK(1);
}

BOOST_AUTO_TEST_CASE(StateRender_initial_state)
{
    sf::RenderWindow window;
    state::GameState game_state;
    render::UIState uiState;
    render::StateRender render(window,game_state, uiState);

    BOOST_CHECK_EQUAL(render.layers.size(), 4);
}

BOOST_AUTO_TEST_CASE(StateRender_render_test) {
    BOOST_CHECK(1);
}
