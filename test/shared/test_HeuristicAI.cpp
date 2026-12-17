#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <limits>

#include "../../src/shared/ai/HeuristicAI.h"
#include "../../src/shared/GameEngine/Engine.h"
#include "../../src/shared/GameEngine/Action.h"
#include "../../src/shared/GameEngine/AttackAction.h"
#include "../../src/shared/GameEngine/CastAction.h"
#include "../../src/shared/GameEngine/Heal.h"
#include "../../src/shared/GameEngine/MoveAction.h"
#include "../../src/shared/GameEngine/HealAction.h"
#include "../../src/shared/GameEngine/ReviveAction.h"
#include "../../src/shared/GameEngine/Resurrection.h"
#include "../../src/shared/GameEngine/Telekinesis.h"
#include "../../src/shared/state/Board.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/Player.h"
#include "../../src/shared/state/PlayablePawn.h"

namespace ai::detail {
double score_action(GameEngine::Action& action, state::GameState& game_state);
}

namespace {

class UnknownAction final : public GameEngine::Action {
public:
    void execute(state::GameState&) override {}
    bool can_apply(state::GameState&) const override { return true; }
};

int distance_to_camp_entries(
    const state::Position& position,
    state::Color color)
{
    const auto& entries = state::Board::camp_info_for(color).entries;
    int distance = std::numeric_limits<int>::max();
    for (const auto& entry : entries) {
        distance = std::min(distance, position.distance_to(entry));
    }
    return distance;
}

}

BOOST_AUTO_TEST_CASE(HeuristicAI_gives_unknown_actions_a_neutral_score)
{
    GameEngine::Engine engine;
    UnknownAction action;
    state::Stone stone(state::Position(0, 0));
    GameEngine::MoveAction move_non_playable(
        &stone,
        state::Position(1, 0));

    BOOST_CHECK_EQUAL(
        ai::detail::score_action(action, engine.get_state()),
        0.0);
    BOOST_CHECK_EQUAL(
        ai::detail::score_action(move_non_playable, engine.get_state()),
        0.0);
}

BOOST_AUTO_TEST_CASE(HeuristicAI_returns_when_game_is_over)
{
    ai::HeuristicAI heuristic_ai;
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    const state::Position camp =
        state::Board::camp_info_for(state::Color::Red).cell;
    game_state.get_stone().set_position(camp);

    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
    BOOST_CHECK_EQUAL(game_state.get_turn(), 0);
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
    const state::Position start(0, -2);
    warrior.set_position(start);
    game_state.get_stone().set_position(start);
    game_state.set_draw({state::Dice::WARRIOR});

    const int initial_distance =
        distance_to_camp_entries(
            game_state.get_stone().get_position(),
            state::Color::Red);

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK_LT(
        distance_to_camp_entries(
            game_state.get_stone().get_position(),
            state::Color::Red),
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

BOOST_AUTO_TEST_CASE(HeuristicAI_moves_the_stone_toward_its_camp)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& warrior = game_state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    const state::Position start(-4, 0);
    warrior.set_position(start);
    game_state.get_stone().set_position(warrior.get_position());
    game_state.set_draw({state::Dice::WARRIOR});

    const int initial_distance =
        distance_to_camp_entries(
            game_state.get_stone().get_position(),
            state::Color::Red);

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK_LT(
        distance_to_camp_entries(
            game_state.get_stone().get_position(),
            state::Color::Red),
        initial_distance);
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_attack_actions)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& attacker = game_state.get_current_player().get_warrior();
    auto& target = game_state.get_players()[1].get_warrior();
    attacker.set_place(state::Place::Arena);
    attacker.set_position(state::Position(0, 0));
    target.set_place(state::Place::Arena);
    target.set_position(state::Position(1, 0));
    game_state.get_stone().set_position(state::Position(5, 0));
    game_state.set_draw({state::Dice::WARRIOR});

    const auto actions = engine.possible_actions();
    BOOST_REQUIRE(std::any_of(
        actions.begin(), actions.end(),
        [](const std::shared_ptr<GameEngine::Action>& action) {
            return std::dynamic_pointer_cast<GameEngine::AttackAction>(action)
                != nullptr;
        }));

    ai::HeuristicAI heuristic_ai;
    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_cast_actions)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& sorcerer = game_state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2, -4));
    game_state.set_draw({state::Dice::SORCERER});

    const auto actions = engine.possible_actions();
    BOOST_REQUIRE(std::any_of(
        actions.begin(), actions.end(),
        [](const std::shared_ptr<GameEngine::Action>& action) {
            return std::dynamic_pointer_cast<GameEngine::CastAction>(action)
                != nullptr;
        }));

    ai::HeuristicAI heuristic_ai;
    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_dragon_moves)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    game_state.get_current_player().get_warrior().set_place(state::Place::Hospital);
    game_state.get_current_player().get_sorcerer().set_place(state::Place::Hospital);
    game_state.get_dragon().set_position(state::Position(0, 0));
    game_state.set_draw({state::Dice::TRISKELL});

    const auto actions = engine.possible_actions();
    BOOST_REQUIRE(std::any_of(
        actions.begin(), actions.end(),
        [&game_state](const std::shared_ptr<GameEngine::Action>& action) {
            const auto move =
                std::dynamic_pointer_cast<GameEngine::MoveAction>(action);
            return move && move->get_pawn() == &game_state.get_dragon();
        }));

    ai::HeuristicAI heuristic_ai;
    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_moves_out_of_camp)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& warrior = game_state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Camp);
    game_state.set_draw({state::Dice::WARRIOR});

    ai::HeuristicAI heuristic_ai;
    heuristic_ai.run(engine);

    BOOST_CHECK_EQUAL(warrior.get_place(), state::Place::Arena);
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_dragon_moves_onto_friendly_and_enemy_pawns)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& current_player = game_state.get_current_player();
    current_player.get_warrior().set_place(state::Place::Arena);
    current_player.get_warrior().set_position(state::Position(-1, 0));
    current_player.get_sorcerer().set_place(state::Place::Hospital);

    auto& enemy = game_state.get_players()[1];
    enemy.get_warrior().set_place(state::Place::Arena);
    enemy.get_warrior().set_position(state::Position(1, 0));
    enemy.get_sorcerer().set_place(state::Place::Hospital);
    game_state.get_dragon().set_position(state::Position(0, 0));
    game_state.get_stone().set_position(state::Position(5, 0));
    game_state.set_draw({state::Dice::TRISKELL});

    const auto actions = engine.possible_actions();
    for (const state::Position& destination : {
             state::Position(-1, 0), state::Position(1, 0)}) {
        BOOST_REQUIRE(std::any_of(
            actions.begin(), actions.end(),
            [&game_state, &destination](
                const std::shared_ptr<GameEngine::Action>& action) {
                const auto move =
                    std::dynamic_pointer_cast<GameEngine::MoveAction>(action);
                return move
                    && move->get_pawn() == &game_state.get_dragon()
                    && move->get_destination() == destination;
            }));
    }

    ai::HeuristicAI heuristic_ai;
    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_recovery_actions)
{
    {
        GameEngine::Engine engine;
        state::GameState& game_state = engine.get_state();
        auto& warrior = game_state.get_current_player().get_warrior();
        warrior.set_place(state::Place::Hospital);
        game_state.set_draw({
            state::Dice::WARRIOR,
            state::Dice::WARRIOR,
            state::Dice::WARRIOR
        });

        const auto actions = engine.possible_actions();
        BOOST_REQUIRE(std::any_of(
            actions.begin(), actions.end(),
            [](const std::shared_ptr<GameEngine::Action>& action) {
                return std::dynamic_pointer_cast<GameEngine::HealAction>(action)
                    != nullptr;
            }));

        ai::HeuristicAI heuristic_ai;
        heuristic_ai.run(engine);

        BOOST_CHECK_EQUAL(warrior.get_place(), state::Place::Camp);
    }

    {
        GameEngine::Engine engine;
        state::GameState& game_state = engine.get_state();
        auto& warrior = game_state.get_current_player().get_warrior();
        warrior.set_place(state::Place::Cimetery);
        game_state.set_draw({
            state::Dice::WARRIOR,
            state::Dice::WARRIOR,
            state::Dice::WARRIOR
        });

        const auto actions = engine.possible_actions();
        BOOST_REQUIRE(std::any_of(
            actions.begin(), actions.end(),
            [](const std::shared_ptr<GameEngine::Action>& action) {
                return std::dynamic_pointer_cast<GameEngine::ReviveAction>(action)
                    != nullptr;
            }));

        ai::HeuristicAI heuristic_ai;
        heuristic_ai.run(engine);

        BOOST_CHECK_EQUAL(warrior.get_place(), state::Place::Camp);
    }
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_heal_and_resurrection_spells)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& sorcerer = game_state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2, -4));
    game_state.get_players()[1].get_warrior().set_place(state::Place::Hospital);
    game_state.get_players()[1].get_sorcerer().set_place(state::Place::Cimetery);
    game_state.get_stone().set_position(state::Position(5, 0));
    game_state.set_draw({state::Dice::SORCERER});

    const auto actions = engine.possible_actions();
    bool has_heal = false;
    bool has_resurrection = false;
    for (const auto& action : actions) {
            const auto cast =
                std::dynamic_pointer_cast<GameEngine::CastAction>(action);
            if (cast) {
                has_heal |= dynamic_cast<GameEngine::Heal*>(cast->get_spell()) != nullptr;
                has_resurrection |=
                    dynamic_cast<GameEngine::Resurrection*>(cast->get_spell()) != nullptr;
            }
    }
    BOOST_REQUIRE(has_heal);
    BOOST_REQUIRE(has_resurrection);

    ai::HeuristicAI heuristic_ai;
    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_telekinesis_into_own_camp)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& sorcerer = game_state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2, -4));
    const auto entry =
        state::Board::camp_info_for(state::Color::Red).entries.front();
    game_state.get_stone().set_position(entry);
    game_state.set_draw({state::Dice::SORCERER});

    const auto actions = engine.possible_actions();
    BOOST_REQUIRE(std::any_of(
        actions.begin(), actions.end(),
        [&game_state](const std::shared_ptr<GameEngine::Action>& action) {
            const auto cast =
                std::dynamic_pointer_cast<GameEngine::CastAction>(action);
            const auto* telekinesis = cast
                ? dynamic_cast<GameEngine::Telekinesis*>(cast->get_spell())
                : nullptr;
            return telekinesis
                && telekinesis->destination
                    == state::Board::camp_info_for(
                        game_state.get_current_player().getColor()).cell;
        }));

    ai::HeuristicAI heuristic_ai;
    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
}

BOOST_AUTO_TEST_CASE(HeuristicAI_scores_moves_while_standing_on_stone)
{
    GameEngine::Engine engine;
    state::GameState& game_state = engine.get_state();
    auto& warrior = game_state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(0, 0));
    game_state.get_stone().set_position(state::Position(0, 0));
    game_state.set_draw({state::Dice::WARRIOR});

    ai::HeuristicAI heuristic_ai;
    BOOST_CHECK_NO_THROW(heuristic_ai.run(engine));
}
