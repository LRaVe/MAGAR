#include <boost/test/unit_test.hpp>

#include "../../src/shared/ai/HeuristicAI.h"
#include "../../src/shared/GameEngine/Engine.h"
#include "../../src/shared/state/Board.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/Player.h"
#include "../../src/shared/state/PlayablePawn.h"
#include "../../src/shared/state/Tile.h"

#include <algorithm>
#include <limits>

namespace {

int distance_to_nearest_star(
    state::GameState& game_state,
    const state::Position& position)
{
    int closest_distance = std::numeric_limits<int>::max();
    for (const auto& tile : game_state.get_board().get_tiles()) {
        if (tile && tile->is_star_tile()) {
            closest_distance = std::min(
                closest_distance,
                position.distance_to(tile->get_position()));
        }
    }
    return closest_distance;
}

}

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

BOOST_AUTO_TEST_CASE(HeuristicAI_moves_stone_toward_own_camp)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::PlayablePawn& warrior =
        game_state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(game_state.get_stone().get_position());
    game_state.set_draw({state::Dice::WARRIOR});

    const state::Position camp =
        state::Board::camp_info_for(state::Color::Red).cell;
    const int initial_distance =
        game_state.get_stone().get_position().distance_to(camp);

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK_LT(
        game_state.get_stone().get_position().distance_to(camp),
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

BOOST_AUTO_TEST_CASE(HeuristicAI_moves_sorcerer_toward_star_for_recovery)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::Player& player = game_state.get_current_player();
    state::PlayablePawn& sorcerer = player.get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(-2, -1));
    player.get_warrior().set_place(state::Place::Hospital);
    game_state.set_draw({state::Dice::SORCERER});

    const int initial_distance =
        distance_to_nearest_star(game_state, sorcerer.get_position());

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK_LT(
        distance_to_nearest_star(game_state, sorcerer.get_position()),
        initial_distance);
}

BOOST_AUTO_TEST_CASE(HeuristicAI_uses_telekinesis_against_enemy_carrier)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::PlayablePawn& sorcerer =
        game_state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2, -4));

    state::PlayablePawn& enemy_warrior =
        game_state.get_players()[1].get_warrior();
    enemy_warrior.set_place(state::Place::Arena);
    enemy_warrior.set_position(game_state.get_stone().get_position());
    game_state.get_dragon().set_position(state::Position(1, 1));
    game_state.set_draw({});

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK(!sorcerer.get_can_action());
}

BOOST_AUTO_TEST_CASE(HeuristicAI_uses_telekinesis_when_dragon_has_stone)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::PlayablePawn& sorcerer =
        game_state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2, -4));
    game_state.set_draw({});

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK(!sorcerer.get_can_action());
}

BOOST_AUTO_TEST_CASE(HeuristicAI_uses_star_spell_to_heal)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::Player& player = game_state.get_current_player();
    state::PlayablePawn& sorcerer = player.get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2, -4));
    player.get_warrior().set_place(state::Place::Hospital);
    game_state.set_draw({});

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK(!sorcerer.get_can_action());
}

BOOST_AUTO_TEST_CASE(HeuristicAI_uses_star_spell_to_resurrect)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::Player& player = game_state.get_current_player();
    state::PlayablePawn& sorcerer = player.get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2, -4));
    player.get_warrior().set_place(state::Place::Cimetery);
    game_state.set_draw({});

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK(!sorcerer.get_can_action());
}

BOOST_AUTO_TEST_CASE(HeuristicAI_prioritizes_healing_a_friendly_pawn)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::PlayablePawn& warrior =
        game_state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Hospital);
    game_state.get_current_player().get_sorcerer().set_place(
        state::Place::Hospital);
    game_state.set_draw({
        state::Dice::WARRIOR,
        state::Dice::WARRIOR,
        state::Dice::WARRIOR
    });

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK(warrior.get_place() == state::Place::Camp);
}

BOOST_AUTO_TEST_CASE(HeuristicAI_prioritizes_reviving_a_friendly_pawn)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    state::PlayablePawn& sorcerer =
        game_state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Cimetery);
    game_state.get_current_player().get_warrior().set_place(
        state::Place::Hospital);
    game_state.set_draw({
        state::Dice::SORCERER,
        state::Dice::SORCERER,
        state::Dice::SORCERER
    });

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK(sorcerer.get_place() == state::Place::Camp);
}
