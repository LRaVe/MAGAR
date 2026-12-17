#include <boost/test/unit_test.hpp>

#include "../../src/shared/ai/RandomAI.h"
#include "../../src/shared/GameEngine/Engine.h"
#include "../../src/shared/state/GameState.h"

BOOST_AUTO_TEST_CASE(RandomAI_choose_action_index_test)
{
    ai::RandomAI random_ai;

    BOOST_CHECK_EQUAL(random_ai.choose_action_index(0), -1);
    BOOST_CHECK_EQUAL(random_ai.choose_action_index(-1), -1);
    BOOST_CHECK_EQUAL(random_ai.choose_action_index(1), 0);

    for (int attempt = 0; attempt < 100; ++attempt) {
        const int index = random_ai.choose_action_index(5);
        BOOST_CHECK_GE(index, 0);
        BOOST_CHECK_LT(index, 5);
    }
}

BOOST_AUTO_TEST_CASE(RandomAI_run_submits_a_legal_action_test)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    game_state.get_current_player().get_warrior().set_place(state::Place::Hospital);
    game_state.get_current_player().get_sorcerer().set_place(state::Place::Hospital);
    game_state.set_draw({});

    const int initial_turn = game_state.get_turn();
    ai::RandomAI random_ai;
    random_ai.run(engine);

    BOOST_CHECK_GT(game_state.get_turn(), initial_turn);
}

BOOST_AUTO_TEST_CASE(RandomAI_returns_when_the_game_is_over)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    game_state.get_stone().set_position(
        state::Board::camp_info_for(state::Color::Red).cell);

    const int initial_turn = game_state.get_turn();
    ai::RandomAI random_ai;
    BOOST_CHECK_NO_THROW(random_ai.run(engine));
    BOOST_CHECK_EQUAL(game_state.get_turn(), initial_turn);
}
