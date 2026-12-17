#include "ai/HeuristicAI.h"
using namespace ai;

#include "GameEngine.h"
using namespace GameEngine;
#include "state.h"
using namespace state;
#include <limits>

struct Weights {
    double win              = 1.0;
    double carry_step       = 0.9;
    double approach_stone   = 0.7;
    double dragon_on_enemy  = 0.6;
    double dragon_away      = 0.6;
    double mage_to_star     = 0.5;
    double revive           = 0.4;
    double heal             = 0.3;
    double telekinesis_step = 0.2;
    double attack           = 0.2;
    double useless          = -0.01;
    double end_turn         = 0.0;
    double never            = -1.0;
};

#include <stdexcept>

constexpr Weights heuristic_weights{};

int dist_to_entries(const state::Position& p, state::Color me) {
    const auto camp = state::Board::camp_info_for(me);
    int best = std::numeric_limits<int>::max();
    for (const state::Position& entry : camp.entries) best = std::min(best, p.distance_to(entry));
    return best;
}

int dist_to_star(const state::Position& p, state::GameState& s) {
    int best = std::numeric_limits<int>::max();
    for (const auto& tile : s.get_board().get_tiles())
        if (tile->is_star_tile()) best = std::min(best, p.distance_to(tile->get_position()));
    return best;
}

double step_score(double weight, int gain) {
    if (gain > 0) return  weight;
    if (gain < 0) return -weight;
    return heuristic_weights.useless;
}

double score_dragon_move(MoveAction& m, GameState& s, Color me) {
    if (m.moves_stone()) return heuristic_weights.never;
    const Position from = m.get_pawn()->get_position();
    const Position dest = m.get_destination();

    for (Player& player : s.get_players()) {
        PlayablePawn* pawns[] = { &player.get_warrior(), &player.get_sorcerer() };
        for (PlayablePawn* p : pawns)
            if (p->get_place() == Place::Arena && p->get_position() == dest)
                return player.getColor() == me ? heuristic_weights.never : heuristic_weights.dragon_on_enemy;
    }
    return step_score(heuristic_weights.dragon_away, dist_to_entries(dest, me) - dist_to_entries(from, me));
}

double score_move(MoveAction& m, GameState& s) {
    const Color me = s.get_current_player().getColor();
    Pawn* pawn = m.get_pawn();
    if (pawn == &s.get_dragon()) return score_dragon_move(m, s, me);

    PlayablePawn* p = pawn->as_playable();
    if (!p) return 0;

    const Position from  = p->get_position();
    const Position dest  = m.get_destination();
    const Position stone = s.get_stone().get_position();
    const bool into_camp = Board::camp_color_at(dest).has_value();

    if (m.moves_stone()) {
        if (into_camp) return heuristic_weights.win;
        return step_score(heuristic_weights.carry_step, dist_to_entries(from, me) - dist_to_entries(dest, me));
    }

    if (into_camp) return heuristic_weights.never;
    if (p->get_place() == Place::Camp)
        return heuristic_weights.approach_stone - 0.01 * dest.distance_to(stone);
    if (from == stone) return heuristic_weights.never;

    if (dynamic_cast<Sorcerer*>(p))
        return step_score(heuristic_weights.mage_to_star, dist_to_star(from, s) - dist_to_star(dest, s));
    return step_score(heuristic_weights.approach_stone, from.distance_to(stone) - dest.distance_to(stone));
}

double score_telekinesis(Telekinesis& tk, GameState& s) {
    const Color me = s.get_current_player().getColor();
    if (Board::camp_color_at(tk.destination)) return heuristic_weights.win;
    const Position stone = s.get_stone().get_position();
    return step_score(heuristic_weights.telekinesis_step,
    dist_to_entries(stone, me) - dist_to_entries(tk.destination, me));
}

namespace ai::detail {

double score_action(
    GameEngine::Action& action,
    state::GameState& game_state) {
    if (dynamic_cast<GameEngine::EndTurnAction*>(&action))  return heuristic_weights.end_turn;
    if (dynamic_cast<GameEngine::HealAction*>(&action))     return heuristic_weights.heal;
    if (dynamic_cast<GameEngine::ReviveAction*>(&action))   return heuristic_weights.revive;
    if (dynamic_cast<GameEngine::AttackAction*>(&action))   return heuristic_weights.attack;

    if (auto* cast = dynamic_cast<GameEngine::CastAction*>(&action)) {
        GameEngine::Spell* spell = cast->get_spell();
        if (dynamic_cast<GameEngine::Heal*>(spell)) return heuristic_weights.heal;
        if (dynamic_cast<GameEngine::Resurrection*>(spell)) return heuristic_weights.revive;
        if (auto* telekinesis = dynamic_cast<Telekinesis*>(spell)) return score_telekinesis(*telekinesis, game_state);
    }

    if (auto* move = dynamic_cast<MoveAction*>(&action)) return score_move(*move, game_state);
    return 0;
}

}

void HeuristicAI::run(GameEngine::Engine& engine) {
    const auto actions = engine.possible_actions();
    if (actions.empty()) {
        return;
    }

    auto best_action = actions.front();
    double best_score = std::numeric_limits<double>::lowest();
    state::GameState& game_state = engine.get_state();

    for (const auto& action : actions) {
        const double score = detail::score_action(*action, game_state);
        if (score > best_score) {
            best_score = score;
            best_action = action;
        }
    }

    engine.submit_action(*best_action);
}