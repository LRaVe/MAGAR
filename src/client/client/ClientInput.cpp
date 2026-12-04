#include "client/ClientInput.h"

#include "GameEngine/Engine.h"
#include "GameEngine/Action.h"
#include "GameEngine/AttackAction.h"
#include "GameEngine/HealAction.h"
#include "GameEngine/ReviveAction.h"
#include "GameEngine/CastAction.h"
#include "GameEngine/Spell.h"
#include "GameEngine/Telekinesis.h"
#include "GameEngine/Heal.h"
#include "GameEngine/Resurrection.h"
#include "GameEngine/MoveAction.h"
#include "render/UIState.h"
#include "GameEngine/EndTurnAction.h"
#include "render/constant.hpp"

#include "SFML/Graphics.hpp"

bool same_position(const state::Position& lhs, const state::Position& rhs)
{
    return lhs.q == rhs.q && lhs.r == rhs.r;
}

int pawn_slot(state::PlayablePawn& pawn)
{
    return pawn.class_dice() == state::Dice::WARRIOR ? 0 : 1;
}




namespace client{


ClientInput::ClientInput(sf::RenderWindow& window, GameEngine::Engine& engine, render::UIState& ui_state) :
    window(window), engine(engine), ui_state(ui_state)
{

}

ClientInput::~ClientInput() = default;

void ClientInput::handle_event(const sf::Event& event) {

}

void ClientInput::refresh() {
    possible_actions = engine.possible_actions();
    ui_state.selected_type.reset();
    ui_state.selected_pawn = nullptr;
}


bool ClientInput::has_action(ActionType type) const {
    for (const auto& action : possible_actions) {
        if (type_for(action) == type) {
            return true;
        }
    }
    return false;
}

std::optional<ActionType> ClientInput::type_for(const std::shared_ptr<GameEngine::Action>& action) const {
    if (std::dynamic_pointer_cast<GameEngine::AttackAction>(action)) {
        return ActionType::Attack;
    }
    if (std::dynamic_pointer_cast<GameEngine::HealAction>(action)) {
        return ActionType::Heal;
    }
    if (std::dynamic_pointer_cast<GameEngine::ReviveAction>(action)) {
        return ActionType::Revive;
    }
    if (const auto cast =
            std::dynamic_pointer_cast<GameEngine::CastAction>(action)) {
        if (dynamic_cast<GameEngine::Heal*>(cast->get_spell())) {
            return ActionType::CastHeal;
        }
        if (dynamic_cast<GameEngine::Resurrection*>(cast->get_spell())) {
            return ActionType::CastResurrection;
        }
        if (dynamic_cast<GameEngine::Telekinesis*>(cast->get_spell())) {
            return ActionType::CastTelekinesis;
        }
    }
    return std::nullopt;
}

state::Pawn* ClientInput::actor_for(const std::shared_ptr<GameEngine::Action>& action) const {
    if (const auto move =
            std::dynamic_pointer_cast<GameEngine::MoveAction>(action)) {
        return move->get_pawn();
    }
    if (const auto attack =
            std::dynamic_pointer_cast<GameEngine::AttackAction>(action)) {
        return attack->get_attacker();
    }
    if (const auto heal =
            std::dynamic_pointer_cast<GameEngine::HealAction>(action)) {
        return heal->target;
    }
    if (const auto revive =
            std::dynamic_pointer_cast<GameEngine::ReviveAction>(action)) {
        return revive->target;
    }
    if (const auto cast =
            std::dynamic_pointer_cast<GameEngine::CastAction>(action)) {
        return cast->get_caster();
    }
    return nullptr;
}

std::vector<std::shared_ptr<GameEngine::Action>>
ClientInput::selected_actions() const
{
    std::optional<ActionType> sel_type = ui_state.selected_type;
    state::Pawn* sel_pawn = ui_state.selected_pawn;

    std::vector<std::shared_ptr<GameEngine::Action>> result;
    if (!sel_type || !sel_pawn) {
        return result;
    }

    for (const auto& action : possible_actions) {
        if (type_for(action) == sel_type
            && actor_for(action) == sel_pawn) {
            result.push_back(action);
        }
    }
    return result;
}

void ClientInput::handle_click(sf::Vector2f position)
{
    std::optional<ActionType> sel_type = ui_state.selected_type;
    state::Pawn* sel_pawn = ui_state.selected_pawn;
    if (!sel_type) {
        return;
    }

    if (sel_pawn) {
        for (const auto& action : selected_actions()) {
            if (is_action_target(action, position)) {
                submit_action(action);
                return;
            }
        }
    }

    ui_state.message = "Cliquez sur une case ou une cible surlignee.";
}

void ClientInput::submit_action(
    const std::shared_ptr<GameEngine::Action>& action)
{
    if (!engine.submit_action(*action)) {
        ui_state.message = "Cette action n'est plus valide.";
        refresh();
        return;
    }
    refresh();
    ui_state.message = "Action effectuee. Choisissez un type d'action.";
}

void ClientInput::submit_end_turn()
{
    GameEngine::EndTurnAction action;
    if (!engine.submit_action(action)) {
        ui_state.message = "Impossible de terminer le tour.";
        return;
    }
    refresh();
    ui_state.message = "Nouveau tour. Choisissez un type d'action.";
}

state::Pawn* ClientInput::pawn_at(sf::Vector2f position) const
{
    state::GameState& game_state = engine.get_state();
    state::Pawn* nearest = nullptr;
    float nearest_distance_squared = render::PAWN_HIT_RADIUS * render::PAWN_HIT_RADIUS;

    for (state::Player& player : game_state.get_players()) {
        state::PlayablePawn* pawns[] = {
            &player.get_warrior(),
            &player.get_sorcerer()
        };
        for (std::size_t slot = 0; slot < 2; ++slot) {
            state::PlayablePawn* pawn = pawns[slot];
            const sf::Vector2f pawn_position =
                render::Transformator::hex_to_pixel(pawn->get_position());
            const float dx = position.x - pawn_position.x;
            const float dy = position.y - pawn_position.y;
            const float distance_squared = dx * dx + dy * dy;
            if (distance_squared <= nearest_distance_squared) {
                nearest = pawn;
                nearest_distance_squared = distance_squared;
            }
        }
    }

    state::Dragon& dragon = game_state.get_dragon();
    const sf::Vector2f dragon_position =
        render::Transformator::hex_to_pixel(dragon.get_position());
    const float dragon_dx = position.x - dragon_position.x;
    const float dragon_dy = position.y - dragon_position.y;
    const float dragon_distance_squared =
        dragon_dx * dragon_dx + dragon_dy * dragon_dy;
    if (dragon_distance_squared <= nearest_distance_squared) {
        nearest = &dragon;
    }

    return nearest;
}

std::optional<state::Position> ClientInput::board_position_at(
    sf::Vector2f position) const
{
    state::GameState& game_state = engine.get_state();
    std::optional<state::Position> nearest;
    float nearest_distance_squared = render::SIZE_HEXA * render::SIZE_HEXA;

    for (const auto& tile : game_state.get_board().get_tiles()) {
        const sf::Vector2f tile_position =
            render::Transformator::hex_to_pixel(tile->get_position());
        const float dx = position.x - tile_position.x;
        const float dy = position.y - tile_position.y;
        const float distance_squared = dx * dx + dy * dy;
        if (distance_squared <= nearest_distance_squared) {
            nearest = tile->get_position();
            nearest_distance_squared = distance_squared;
        }
    }
    return nearest;
}

bool ClientInput::is_action_target(
    const std::shared_ptr<GameEngine::Action>& action,
    sf::Vector2f position) const
{
    if (const auto move =
            std::dynamic_pointer_cast<GameEngine::MoveAction>(action)) {
        const auto clicked_position = board_position_at(position);
        return clicked_position
            && same_position(*clicked_position, move->get_destination());
    }

    if (const auto attack =
            std::dynamic_pointer_cast<GameEngine::AttackAction>(action)) {
        return pawn_at(position) == attack->get_target();
    }

    if (const auto heal =
            std::dynamic_pointer_cast<GameEngine::HealAction>(action)) {
        return pawn_at(position) == heal->target;
    }

    if (const auto revive =
            std::dynamic_pointer_cast<GameEngine::ReviveAction>(action)) {
        return pawn_at(position) == revive->target;
    }

    if (const auto cast =
            std::dynamic_pointer_cast<GameEngine::CastAction>(action)) {
        if (const auto heal =
                dynamic_cast<GameEngine::Heal*>(cast->get_spell())) {
            return pawn_at(position) == heal->target;
        }
        if (const auto resurrection =
                dynamic_cast<GameEngine::Resurrection*>(cast->get_spell())) {
            return pawn_at(position) == resurrection->target;
        }
        if (const auto telekinesis =
                dynamic_cast<GameEngine::Telekinesis*>(cast->get_spell())) {
            const auto clicked_position = board_position_at(position);
            return clicked_position
                && same_position(*clicked_position,
                                 telekinesis->destination);
        }
    }

    return false;
}

}