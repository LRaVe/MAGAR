#include "ai/HeuristicAI.h"
#include "GameEngine/Engine.h"
#include "GameEngine/Action.h"
#include "GameEngine/AttackAction.h"
#include "GameEngine/EndTurnAction.h"
#include "GameEngine/MoveAction.h"
#include "state/Board.h"
#include "state/GameState.h"
#include "state/Player.h"
#include "state/PlayablePawn.h"

#include <limits>
#include <stdexcept>

namespace {

int score_action(GameEngine::Action& action, state::GameState& game_state) {
    using namespace GameEngine;
    using namespace state;

    if (dynamic_cast<EndTurnAction*>(&action)) {
        return -1000;
    }

    if (dynamic_cast<AttackAction*>(&action)) {
        return 5;
    }

    auto* move = dynamic_cast<MoveAction*>(&action);
    if (!move) {
        return 0;
    }

    const Position destination = move->get_destination();
    const Position stone_position = game_state.get_stone().get_position();
    const Color player_color = game_state.get_current_player().getColor();
    const Position camp = Board::camp_info_for(player_color).cell;

    if (move->moves_stone()) {
        const auto destination_camp = Board::camp_color_at(destination);
        if (destination_camp) {
            return *destination_camp == player_color ? 100000 : -100000;
        }

        return (stone_position.distance_to(camp)
                - destination.distance_to(camp)) * 100;
    }

    PlayablePawn* pawn = move->get_pawn()->as_playable();
    if (!pawn || pawn->get_color() != player_color) {
        return 0;
    }

    if (pawn->get_position() == stone_position) {
        return -100;
    }

    return (pawn->get_position().distance_to(stone_position)
            - destination.distance_to(stone_position)) * 10;
}

}

namespace ai {

void HeuristicAI::run(GameEngine::Engine& engine) {
    const auto actions = engine.possible_actions();
    if (actions.empty()) {
        return;
    }

    auto best_action = actions.front();
    int best_score = std::numeric_limits<int>::lowest();
    state::GameState& game_state = engine.get_state();

    for (const auto& action : actions) {
        const int score = score_action(*action, game_state);
        if (score > best_score) {
            best_score = score;
            best_action = action;
        }
    }

    if (!engine.submit_action(*best_action)) {
        throw std::logic_error("HeuristicAI selected an action rejected by the engine");
    }
}

}
