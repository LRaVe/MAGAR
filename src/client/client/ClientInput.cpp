#include "client/ClientInput.h"
using namespace client;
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

bool is_spell_action(render::ActionType type) {
    return type == render::ActionType::CastHeal
        || type == render::ActionType::CastResurrection
        || type == render::ActionType::CastTelekinesis;
}



    bool ClientInput::has_actions(render::ActionType action_type){
        for (const auto& action : possible_actions) {
            if (type_for(action) == action_type) {
                return true;
            }
        }
        return false;
    }



ClientInput::ClientInput(sf::RenderWindow& window, GameEngine::Engine& engine, render::UIState& ui_state) :
    window(window), engine(engine), ui_state(ui_state)
{
    refresh();
}

ClientInput::~ClientInput() = default;

void ClientInput::handle_event(const sf::Event& event)
{
    process_event(event);
    update_ui();
}

void ClientInput::update_ui() {
    for (std::size_t i = 0; i < ui_state.action_buttons.size(); ++i) {
        const render::ActionType type = render::ACTION_BUTTON_DEFS[i].type;
        ui_state.action_buttons[i].available = has_action(type);
        ui_state.action_buttons[i].selected  = (ui_state.selected_type == type);
    }
    for (std::size_t i = 0; i < ui_state.actor_buttons.size(); ++i) {
        state::Pawn* actor = actor_for_button(i);
        ui_state.actor_buttons[i].available = has_actor_actions(actor);
        ui_state.actor_buttons[i].selected  = (actor == ui_state.selected_pawn);
    }

    ui_state.highlights.clear();
    ui_state.selected_position.reset();
    if (ui_state.selected_pawn)
        ui_state.selected_position = render::Transformator::pawn_to_pixel(*ui_state.selected_pawn);
    for (const auto& action : selected_actions())
        add_highlight(action);
}

void ClientInput::process_event(const sf::Event& event) {
    if (event.type == sf::Event::KeyPressed
        && event.key.code == sf::Keyboard::Escape) {
        ui_state.selected_type.reset();
        ui_state.selected_pawn = nullptr;
        ui_state.message = "Choisissez un type d'action.";
        return;
        }

    if (event.type != sf::Event::MouseButtonPressed
        || event.mouseButton.button != sf::Mouse::Left) {
        return;
        }

    const sf::Vector2i pixel(event.mouseButton.x, event.mouseButton.y);
    const sf::Vector2f position = window.mapPixelToCoords(pixel);

    if (ui_state.end_turn_button.bounds.contains(position)) {
        submit_end_turn();
        return;
    }

    for (std::size_t i = 0; i < ui_state.action_buttons.size(); ++i) {
        if (!ui_state.action_buttons[i].bounds.contains(position)) {
            continue;
        }
        const render::ActionType type = render::ACTION_BUTTON_DEFS[i].type;
        if (!has_actions(type)) {
            ui_state.message = "Aucune action de ce type n'est disponible.";
            return;
        }
        ui_state.selected_type = type;
        if (is_spell_action(type)) {
            ui_state.selected_pawn = &engine.get_state().get_current_player().get_sorcerer();
            ui_state.message = "Cliquez sur une cible surlignee.";
        } else {
            ui_state.selected_pawn = nullptr;
            ui_state.message = "Choisissez un pion dans la colonne de droite.";
        }
        return;
    }

    for (std::size_t i = 0; i < ui_state.actor_buttons.size(); ++i) {
        if (!ui_state.actor_buttons[i].bounds.contains(position)) {
            continue;
        }
        if (!ui_state.selected_type) {
            ui_state.message = "Choisissez d'abord un type d'action.";
            return;
        }

        state::Pawn* actor = actor_for_button(i);
        if (!has_actor_actions(actor)) {
            ui_state.message = "Ce pion ne peut pas faire cette action.";
            return;
        }
        ui_state.selected_pawn = actor;
        ui_state.message = "Cliquez sur une case ou une cible surlignee.";
        return;
    }

    handle_click(position);
}

    state::Pawn* ClientInput::actor_for_button(std::size_t slot) const
{
    state::GameState& game_state = engine.get_state();
    state::Player& player = game_state.get_current_player();
    switch (slot) {
    case 0:
        return &player.get_warrior();
    case 1:
        return &player.get_sorcerer();
    case 2:
        return &game_state.get_dragon();
    default:
        return nullptr;
    }
}


    bool ClientInput::has_actor_actions(state::Pawn* actor) const {
    if (!ui_state.selected_type || !actor) {
        return false;
    }
    return std::any_of(
        possible_actions.begin(),
        possible_actions.end(),
        [this, actor](const auto& action) {
            return type_for(action) == ui_state.selected_type
                && actor_for(action) == actor;
        });
}



void ClientInput::refresh() {
    possible_actions = engine.possible_actions();
    ui_state.clear_selection();
}


bool ClientInput::has_action(render::ActionType type) const {
    for (const auto& action : possible_actions) {
        if (type_for(action) == type) {
            return true;
        }
    }
    return false;
}

std::optional<render::ActionType> ClientInput::type_for(const std::shared_ptr<GameEngine::Action>& action) const {
    if (const auto move =
            std::dynamic_pointer_cast<GameEngine::MoveAction>(action)) {
        return move->moves_stone()
            ? render::ActionType::MoveWithStone
            : render::ActionType::Move;
    }
    if (std::dynamic_pointer_cast<GameEngine::AttackAction>(action)) {
        return render::ActionType::Attack;
    }
    if (std::dynamic_pointer_cast<GameEngine::HealAction>(action)) {
        return render::ActionType::Heal;
    }
    if (std::dynamic_pointer_cast<GameEngine::ReviveAction>(action)) {
        return render::ActionType::Revive;
    }
    if (const auto cast =
            std::dynamic_pointer_cast<GameEngine::CastAction>(action)) {
        if (dynamic_cast<GameEngine::Heal*>(cast->get_spell())) {
            return render::ActionType::CastHeal;
        }
        if (dynamic_cast<GameEngine::Resurrection*>(cast->get_spell())) {
            return render::ActionType::CastResurrection;
        }
        if (dynamic_cast<GameEngine::Telekinesis*>(cast->get_spell())) {
            return render::ActionType::CastTelekinesis;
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

std::vector<std::shared_ptr<GameEngine::Action>> ClientInput::selected_actions() const
{
    std::optional<render::ActionType> sel_type = ui_state.selected_type;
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

void ClientInput::handle_click(sf::Vector2f position) {
    std::optional<render::ActionType> sel_type = ui_state.selected_type;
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

void ClientInput::submit_action(const std::shared_ptr<GameEngine::Action>& action) {
    if (!engine.submit_action(*action)) {
        ui_state.message = "Cette action n'est plus valide.";
        refresh();
        return;
    }
    refresh();
    ui_state.message = "Action effectuee. Choisissez un type d'action.";
}

void ClientInput::submit_end_turn() {
    GameEngine::EndTurnAction action;
    if (!engine.submit_action(action)) {
        ui_state.message = "Impossible de terminer le tour.";
        return;
    }
    refresh();
    ui_state.message = "Nouveau tour. Choisissez un type d'action.";
}

state::Pawn* ClientInput::pawn_at(sf::Vector2f position) const {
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
                render::Transformator::pawn_to_pixel(*pawn);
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
    const sf::Vector2f dragon_position = render::Transformator::hex_to_pixel(dragon.get_position());
    const float dragon_dx = position.x - dragon_position.x;
    const float dragon_dy = position.y - dragon_position.y;
    const float dragon_distance_squared = dragon_dx * dragon_dx + dragon_dy * dragon_dy;
    if (dragon_distance_squared <= nearest_distance_squared) {
        nearest = &dragon;
    }

    return nearest;
}

std::optional<state::Position> ClientInput::board_position_at(sf::Vector2f position) const {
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

bool ClientInput::is_action_target(const std::shared_ptr<GameEngine::Action>& action, sf::Vector2f position) const {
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

void ClientInput::add_highlight(std::shared_ptr<GameEngine::Action> action) {
    if (const auto move = std::dynamic_pointer_cast<GameEngine::MoveAction>(action))
        ui_state.highlights.emplace_back(render::Transformator::hex_to_pixel(move->get_destination()), true, render::HighlightStyle::MoveHighlight);
    else if (const auto attack = std::dynamic_pointer_cast<GameEngine::AttackAction>(action))
        ui_state.highlights.emplace_back(render::Transformator::pawn_to_pixel(*attack->get_target()), false, render::HighlightStyle::AttackHighlight);
    else if (const auto heal = std::dynamic_pointer_cast<GameEngine::HealAction>(action))
        ui_state.highlights.emplace_back(render::Transformator::pawn_to_pixel(*heal->target),false, render::HighlightStyle::HealHighlight);
    else if (const auto revive = std::dynamic_pointer_cast<GameEngine::ReviveAction>(action))
        ui_state.highlights.emplace_back(render::Transformator::pawn_to_pixel(*revive->target),false, render::HighlightStyle::ReviveHighlight);
    else if (const auto cast = std::dynamic_pointer_cast<GameEngine::CastAction>(action)) {
        if (const auto heal_cast = dynamic_cast<GameEngine::Heal*>(cast->get_spell()))
            ui_state.highlights.emplace_back(render::Transformator::pawn_to_pixel(*heal_cast->target),false, render::HighlightStyle::HealHighlight);
        else if (const auto resurrection_cast = dynamic_cast<GameEngine::Resurrection*>(cast->get_spell()))
            ui_state.highlights.emplace_back(render::Transformator::pawn_to_pixel(*resurrection_cast->target),false, render::HighlightStyle::ReviveHighlight);
        else if (const auto telekinesis = dynamic_cast<GameEngine::Telekinesis*>(cast->get_spell()))
            ui_state.highlights.emplace_back(render::Transformator::hex_to_pixel(telekinesis->destination),true, render::HighlightStyle::MoveHighlight);
    }
}
