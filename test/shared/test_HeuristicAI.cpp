#include <boost/test/unit_test.hpp>

#include "../../src/shared/ai/HeuristicAI.h"
#include "../../src/shared/GameEngine/Engine.h"
#include "../../src/shared/state/Board.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/Player.h"
#include "../../src/shared/state/PlayablePawn.h"

BOOST_AUTO_TEST_CASE(HeuristicAI_moves_toward_the_stone)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::PlayablePawn& warrior =
        game_state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(3, -1));
    game_state.set_draw({state::Dice::WARRIOR});

    const state::Position stone_position =
        game_state.get_stone().get_position();
    const int initial_distance =
        warrior.get_position().distance_to(stone_position);

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK_LT(
        warrior.get_position().distance_to(stone_position),
        initial_distance);
}

BOOST_AUTO_TEST_CASE(HeuristicAI_takes_an_immediate_win)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::PlayablePawn& warrior =
        game_state.get_current_player().get_warrior();
    const state::Position camp =
        state::Board::camp_info_for(state::Color::Red).cell;
    const state::Position camp_entry =
        state::Board::camp_info_for(state::Color::Red).entries.front();

    warrior.set_place(state::Place::Arena);
    warrior.set_position(camp_entry);
    game_state.get_stone().set_position(camp_entry);
    game_state.set_draw({state::Dice::WARRIOR});

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK(game_state.get_stone().get_position() == camp);
}
