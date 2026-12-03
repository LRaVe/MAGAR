#include "GameEngine/RuleEngine.h"
#include "state/GameState.h"
#include "state/PlayablePawn.h"
#include "state/Sorcerer.h"
#include "state/Warrior.h"
#include "state/Player.h"
#include "state/Board.h"
#include "state/Dragon.h"
#include "state/Pawn.h"
#include "GameEngine/Action.h"
#include "GameEngine/AttackAction.h"
#include "GameEngine/MoveAction.h"
#include "GameEngine/HealAction.h"
#include "GameEngine/ReviveAction.h"
#include "GameEngine/Heal.h"
#include "GameEngine/Resurrection.h"
#include "GameEngine/Telekinesis.h"
#include <memory>
#include <array>
#include <utility>

#include "CastAction.h"

namespace GameEngine {

namespace {

class OwnedCastAction : public CastAction {
public:
    OwnedCastAction(state::Sorcerer* caster, std::shared_ptr<Spell> spell)
        : CastAction(caster, spell.get()), spell_(std::move(spell))
    {
    }

private:
    std::shared_ptr<Spell> spell_;
};

}

RuleEngine::RuleEngine() = default;

RuleEngine::~RuleEngine() = default;

std::optional<std::array<state::Position, 4>> RuleEngine::camp_entries_for(
    state::Color color)
{
    switch (color) {
    case state::Color::Red:
        return std::array{
            state::Position(-4, -1),
            state::Position(-3, -2),
            state::Position(-2, -3),
            state::Position(-1, -4)
        };
    case state::Color::Blue:
        return std::array{
            state::Position(5, -4),
            state::Position(5, -3),
            state::Position(5, -2),
            state::Position(5, -1)
        };
    case state::Color::Green:
        return std::array{
            state::Position(-5, 1),
            state::Position(-5, 2),
            state::Position(-5, 3),
            state::Position(-5, 4)
        };
    case state::Color::Yellow:
        return std::array{
            state::Position(1, 4),
            state::Position(2, 3),
            state::Position(3, 2),
            state::Position(4, 1)
        };
    }
    return std::nullopt;
}

bool RuleEngine::is_valid(state::GameState& game_state, Action& action) {
    return action.can_apply(game_state);
}

std::vector<std::shared_ptr<Action>> RuleEngine::possible_actions(state::GameState& game_state) {
    std::vector<std::shared_ptr<Action>> actions;

    const auto&  draw = game_state.get_draw_dice().get_draw();

    state::Player& current_player = game_state.get_current_player();
    state::PlayablePawn* pawns[] = {
        &current_player.get_warrior(),
        &current_player.get_sorcerer()
    };

    const auto add_move_actions = [&](state::Pawn* pawn,
                                      const state::Position& destination) {
        auto move = std::make_shared<MoveAction>(pawn, destination);
        if (move->can_apply(game_state)) {
            actions.push_back(std::move(move));
        }
        auto move_with_stone =
            std::make_shared<MoveAction>(pawn, destination, true);
        if (move_with_stone->can_apply(game_state)) {
            actions.push_back(std::move(move_with_stone));
        }
    };

    state::Sorcerer& sorcerer = current_player.get_sorcerer();
    if (sorcerer.get_place() == state::Place::Arena && sorcerer.can_spell) {
        const auto add_cast_action = [&](std::shared_ptr<Spell> spell) {
            if (can_cast(sorcerer, *spell, game_state)) {
                actions.push_back(std::make_shared<OwnedCastAction>(
                    &sorcerer, std::move(spell)));
            }
        };

        for (state::Player& player : game_state.get_players()) {
            state::PlayablePawn* targets[] = {
                &player.get_warrior(),
                &player.get_sorcerer()
            };
            for (state::PlayablePawn* target : targets) {
                if (target->get_place() == state::Place::Hospital) {
                    add_cast_action(std::make_shared<Heal>(target));
                }
                if (target->get_place() == state::Place::Cimetery) {
                    add_cast_action(std::make_shared<Resurrection>(target));
                }
            }
        }

        Telekinesis telekinesis(state::Position(0, 0));
        for (const state::Position& destination :
             telekinesis.ListOfMoves(game_state)) {
            add_cast_action(std::make_shared<Telekinesis>(destination));
        }
    }

    for (state::PlayablePawn* pawn : pawns) {
        // verification soin (Hospital -> Camp)
        if (pawn->get_place() == state::Place::Hospital && can_heal(*pawn, game_state)) {
            actions.push_back(std::make_shared<HealAction>(pawn, draw));
        }
        // verification resurrection (Cimetery -> Camp)
        if (pawn->get_place() == state::Place::Cimetery && can_revive(*pawn, game_state)) {
            actions.push_back(std::make_shared<ReviveAction>(pawn, draw));
        }
        if (pawn->get_place() == state::Place::Camp) {
            const auto entries = camp_entries_for(pawn->get_color());
            if (entries) {
                for (const state::Position& entry : *entries) {
                    add_move_actions(pawn, entry);
                }
            }
            continue;
        }
        // combat et déplacement
        if (pawn->get_place() != state::Place::Arena) {
            continue; // si pawn n'est pas dans Arena, il ne peut ni bouger ni attaquer
        }

        const state::Position origin = pawn->get_position();
        for (const state::Position& destination : origin.neighbors()) {
            add_move_actions(pawn, destination);
        }
        // attaques possibles
        if (game_state.has_attacked_this_turn(*pawn)) {
            continue;
        }

        for (state::Player& player : game_state.get_players()) {
            if (player.getColor() == current_player.getColor()) {
                continue; // pas d'attaque sur soi-même
            }

            state::PlayablePawn* targets[] = {
                &player.get_warrior(),
                &player.get_sorcerer()
            };
            for (state::PlayablePawn* target : targets) {
                if (target->get_place() == state::Place::Arena
                    && can_attack(*pawn, *target, game_state)) {
                    actions.push_back(std::make_shared<AttackAction>(pawn, target));
                }
            }
        }
    }

    if (game_state.get_draw_dice().has_dice(state::TRISKELL)) {
        state::Dragon& dragon = game_state.get_dragon();
        for (const state::Position& destination : dragon.get_position().neighbors()) {
            add_move_actions(&dragon, destination);
        }
    }

    return actions;
}

bool RuleEngine::can_move(state::PlayablePawn& pawn,
                              const state::Position& destination,
                              state::GameState& game_state) {
    MoveAction action(&pawn, destination);
    return action.can_apply(game_state);
}

bool RuleEngine::can_attack(state::PlayablePawn& attacker,
                                state::PlayablePawn& target,
                                state::GameState& game_state)
{
    if (game_state.has_attacked_this_turn(attacker)) {
        return false;
    }
    AttackAction action(&attacker, &target);
    return action.can_apply(game_state);
}

bool RuleEngine::can_cast(state::Sorcerer& caster,
                          Spell& spell,
                          state::GameState& game_state) {
    // le sorcier doit être vivant sur le plateau
    if (caster.get_place() != state::Place::Arena || !caster.can_spell) {
        return false;
    }

    CastAction action(&caster, &spell);
    return action.isOnStarTile(game_state);
}

bool RuleEngine::can_heal(state::PlayablePawn& pawn, state::GameState& game_state)
{
    HealAction action(&pawn, game_state.get_draw_dice().get_draw());
    return action.can_apply(game_state);
}

bool RuleEngine::can_revive(state::PlayablePawn& pawn, state::GameState& game_state)
{
    ReviveAction action(&pawn, game_state.get_draw_dice().get_draw());
    return action.can_apply(game_state);
}
}
