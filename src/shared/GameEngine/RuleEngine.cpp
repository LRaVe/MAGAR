#include "GameEngine/RuleEngine.h"
#include "state/GameState.h"
#include "state/PlayablePawn.h"
#include "state/Sorcerer.h"
#include "state/Warrior.h"
#include "state/Player.h"
#include "state/Board.h"
#include "Action.h"
#include "AttackAction.h"
#include "MoveAction.h"
#include "HealAction.h"
#include "ReviveAction.h"
#include "Telekinesis.h"
#include "Heal.h"
#include "Resurrection.h"
#include "CastAction.h"
#include "Spell.h"
#include "EndTurnAction.h"

#include "GameOverManager.h"
#include <memory>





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
            state::Position(0, -5),
            state::Position(-1, -4),
            state::Position(-3, -2),
            state::Position(-2, -3)
        };
        case state::Color::Blue:
            return std::array{
            state::Position(5, -5),
            state::Position(5, -4),
            state::Position(5, -3),
            state::Position(5, -2)
        };
        case state::Color::Green:
            return std::array{
            state::Position(-5, 5),
            state::Position(-5, 2),
            state::Position(-5, 3),
            state::Position(-5, 4)
        };
        case state::Color::Yellow:
            return std::array{
            state::Position(0, 5),
            state::Position(2, 3),
            state::Position(3, 2),
            state::Position(1, 4)
        };
        }
        return std::nullopt;
    }

    std::optional<state::Position> RuleEngine::camp_position_for(state::Color color)
    {
        switch (color) {
        case state::Color::Red:
            return state::Position(-6, 0); // Juste derrière les entrées rouges
        case state::Color::Blue:
            return state::Position(6, -6); // Juste derrière les entrées bleues
        case state::Color::Green:
            return state::Position(-6, 6); // Juste derrière les entrées vertes
        case state::Color::Yellow:
            return state::Position(6, 0);  // Juste derrière les entrées jaunes
        }
        return std::nullopt;
    }

bool RuleEngine::is_valid(state::GameState& game_state, Action& action) {
    // Identifier le type d'action puis appliquer la règle correspondante.
    return action.can_apply(game_state);
}

std::vector<std::shared_ptr<Action>> RuleEngine::possible_actions(state::GameState& game_state){

    if (GameOverManager::is_game_over(game_state))
    {
        GameOverManager::end_game(game_state); // Affiche le gagnant
        return {}; // Renvoie une liste vide : le jeu devrait s'arrêter immédiatement
    }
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

        // Si le pion est au Camp, on propose les 4 entrées
        if (pawn->get_place() == state::Place::Camp) {
            const auto entries = camp_entries_for(pawn->get_color());
            if (entries) {
                for (const auto& entry : *entries) {
                    // can_move vérifie si la case est libre et si le dé est disponible
                    if (can_move(*pawn, entry, game_state)) {
                        actions.push_back(std::make_shared<MoveAction>(pawn, entry));
                    }
                }
            }
            continue; // Un pion au camp ne peut pas encore faire de mouvements normaux ni attaquer
        }

        const auto camp_pos = camp_position_for(pawn->get_color());
        if (camp_pos && can_move(*pawn, *camp_pos, game_state)) {
            // On propose l'action de rentrer au Camp
            actions.push_back(std::make_shared<MoveAction>(pawn, *camp_pos));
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

    actions.push_back(std::make_shared<EndTurnAction>());

    return actions; }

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
    AttackAction action(&attacker, &target);
    return action.can_apply(game_state); // Délégation complète et sans doublon !
}

bool RuleEngine::can_cast(state::Sorcerer& caster,
                          Spell& spell,
                          state::GameState& game_state) {
    // le sorcier doit être vivant sur le plateau
    if (caster.get_place() != state::Place::Arena) {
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
