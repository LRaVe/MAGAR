#include "GameEngine/RuleEngine.h"
#include "state/GameState.h"
#include "state/PlayablePawn.h"
#include "state/Sorcerer.h"
#include "state/Warrior.h"
#include "state/Player.h"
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

// Fonctions d'aide et classes internes

class OwnedCastAction : public CastAction {
public:
    OwnedCastAction(state::Sorcerer* caster, std::shared_ptr<Spell> spell)
        : CastAction(caster, spell.get()), spell_(std::move(spell)){
    }

private:
    std::shared_ptr<Spell> spell_;
};

void add_move_actions(state::Pawn* pawn,
                      const state::Position& destination,
                      state::GameState& game_state,
                      std::vector<std::shared_ptr<Action>>& actions)
{
    auto move = std::make_shared<MoveAction>(pawn, destination);
    if (move->can_apply(game_state)) {
        actions.push_back(std::move(move));
    }
    auto move_with_stone = std::make_shared<MoveAction>(pawn, destination, true);
    if (move_with_stone->can_apply(game_state)) {
        actions.push_back(std::move(move_with_stone));
    }
}

// Attaques
void possible_attacks(state::GameState& game_state,
                      std::vector<std::shared_ptr<Action>>& actions,
                      state::Player& current_player,
                      state::PlayablePawn* pawn,
                      RuleEngine& rules)
{
    for (state::Player& player : game_state.get_players()) {
        if (player.getColor() == current_player.getColor()) {
            continue; // Pas d'attaque sur soi-même
        }

        state::PlayablePawn* targets[] = {
            &player.get_warrior(),
            &player.get_sorcerer()
        };
        for (state::PlayablePawn* target : targets) {
            if (target->get_place() == state::Place::Arena
                && rules.can_attack(*pawn, *target, game_state)) {
                actions.push_back(std::make_shared<AttackAction>(pawn, target));
            }
        }
    }
}

// Sorts
void possible_spells(state::GameState& game_state,
                     std::vector<std::shared_ptr<Action>>& actions,
                     state::Player& current_player,
                     RuleEngine& rules)
{
    state::Sorcerer& sorcerer = current_player.get_sorcerer();
    if (sorcerer.get_place() != state::Place::Arena || !sorcerer.get_can_action()) {
        return;
    }

    const auto add_cast_action = [&](std::shared_ptr<Spell> spell) {
        if (rules.can_cast(sorcerer, *spell, game_state)) {
            actions.push_back(std::make_shared<OwnedCastAction>(&sorcerer, std::move(spell)));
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
    for (const state::Position& destination : telekinesis.ListOfMoves(game_state)) {
        add_cast_action(std::make_shared<Telekinesis>(destination));
    }
}

// Soins et resurrection
void possible_recoveries(state::GameState& game_state,
                        std::vector<std::shared_ptr<Action>>& actions,
                        state::PlayablePawn* pawn,
                        RuleEngine& rules)
{
    const auto& draw = game_state.get_draw_dice().get_draw();

    if (pawn->get_place() == state::Place::Hospital && rules.can_heal(*pawn, game_state)) {
        actions.push_back(std::make_shared<HealAction>(pawn, draw));
    }
    if (pawn->get_place() == state::Place::Cimetery && rules.can_revive(*pawn, game_state)) {
        actions.push_back(std::make_shared<ReviveAction>(pawn, draw));
    }
}

// Déplacements d'un pion
void possible_pawn_moves(state::GameState& game_state,
                        std::vector<std::shared_ptr<Action>>& actions,
                        state::PlayablePawn* pawn,
                        RuleEngine& rules)
{
    if (pawn->get_place() == state::Place::Camp) {
        const auto entries = state::Board::camp_info_for(pawn->get_color()).entries;
        for (const auto& entry : entries) {
            if (rules.can_move(*pawn, entry, game_state)) {
                actions.push_back(std::make_shared<MoveAction>(pawn, entry));
            }
        }
        return;
    }

    const auto camp_pos = state::Board::camp_info_for(pawn->get_color()).cell;
    if (rules.can_move(*pawn, camp_pos, game_state)) {
        add_move_actions(pawn, camp_pos, game_state, actions);
    }

    if (pawn->get_place() == state::Place::Arena) {
        const state::Position origin = pawn->get_position();
        for (const state::Position& destination : origin.neighbors()) {
            add_move_actions(pawn, destination, game_state, actions);
        }
    }
}

// Déplacement du dragon
void possible_dragon_moves(state::GameState& game_state,
                          std::vector<std::shared_ptr<Action>>& actions)
{
    if (game_state.get_draw_dice().has_dice(state::TRISKELL)) {
        state::Dragon& dragon = game_state.get_dragon();
        for (const state::Position& destination : dragon.get_position().neighbors()) {
            add_move_actions(&dragon, destination, game_state, actions);
        }
    }
}

} // namespace anonymous

RuleEngine::RuleEngine() = default;

RuleEngine::~RuleEngine() = default;

bool RuleEngine::is_valid(state::GameState& game_state, Action& action) {
    return action.can_apply(game_state);
}


std::vector<std::shared_ptr<Action>> RuleEngine::possible_actions(state::GameState& game_state)
{
    // Fin de partie
    if (GameOverManager::is_game_over(game_state)) {
        GameOverManager::end_game(game_state);
        return {};
    }

    std::vector<std::shared_ptr<Action>> actions;
    state::Player& current_player = game_state.get_current_player();

    // Sorts
    possible_spells(game_state, actions, current_player, *this);

    // Actions pour chaque pion (Guerrier et Sorcier)
    state::PlayablePawn* pawns[] = {
        &current_player.get_warrior(),
        &current_player.get_sorcerer()
    };

    for (state::PlayablePawn* pawn : pawns) {
        possible_recoveries(game_state, actions, pawn, *this);
        possible_pawn_moves(game_state, actions, pawn, *this);

        if (pawn->get_place() == state::Place::Arena) {
            possible_attacks(game_state, actions, current_player, pawn, *this);
        }
    }

    // mouvement du dragon si un dé TRISKELL est disponible
    possible_dragon_moves(game_state, actions);

    // Fin de tour
    actions.push_back(std::make_shared<EndTurnAction>());

    return actions;
}

// vérifications
bool RuleEngine::can_move(state::PlayablePawn& pawn,
                          const state::Position& destination,
                          state::GameState& game_state) {
    MoveAction action(&pawn, destination);
    return action.can_apply(game_state);
}

bool RuleEngine::can_attack(state::PlayablePawn& attacker,
                            state::PlayablePawn& target,
                            state::GameState& game_state) {
    AttackAction action(&attacker, &target);
    return action.can_apply(game_state);
}

bool RuleEngine::can_cast(state::Sorcerer& caster,
                          Spell& spell,
                          state::GameState& game_state) {
    if (caster.get_place() != state::Place::Arena) {
        return false;
    }
    CastAction action(&caster, &spell);
    return action.isOnStarTile(game_state);
}

bool RuleEngine::can_heal(state::PlayablePawn& pawn, state::GameState& game_state) {
    HealAction action(&pawn, game_state.get_draw_dice().get_draw());
    return action.can_apply(game_state);
}

bool RuleEngine::can_revive(state::PlayablePawn& pawn, state::GameState& game_state) {
    ReviveAction action(&pawn, game_state.get_draw_dice().get_draw());
    return action.can_apply(game_state);
}

} // namespace GameEngine