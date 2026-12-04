#include <iostream>

#include "constant.hpp"
#include "GameEngine/AttackAction.h"
#include "GameEngine/CastAction.h"
#include "GameEngine/Heal.h"
#include "GameEngine/HealAction.h"
#include "GameEngine/MoveAction.h"
#include "GameEngine/Resurrection.h"
#include "GameEngine/ReviveAction.h"
#include "GameEngine/Telekinesis.h"
#include "render/UIState.h"
#include "state/Pawn.h"
#include "state/PlayablePawn.h"
using namespace render;

UILayer::UILayer() {
    if (!font.loadFromFile( "assets/fonts/PirataOne.ttf")) {
        std::cerr << "Police not found\n";
    }
}

UILayer::~UILayer() = default;

void UILayer::render(sf::RenderWindow& window, UIState& ui_state) {
    draw_buttons(window, ui_state);
    draw_highlights(window, ui_state);
}

void UILayer::draw_buttons(sf::RenderWindow& window, UIState& ui_state) {
    for (std::size_t i = 0; i < ui_state.action_buttons.size(); ++i) {
        const sf::FloatRect& bounds = ui_state.action_buttons[i];
        sf::RectangleShape shape({bounds.width, bounds.height});
        shape.setPosition({bounds.left, bounds.top});
        shape.setFillColor(sf::Color{188,0,0,170});
        shape.setOutlineThickness(1.f);
        shape.setOutlineColor(sf::Color::Black);
        window.draw(shape);

        sf::Text text(ACTION_LABELS[i], font);
        text.setCharacterSize(24);
        text.setFillColor(sf::Color::White);
        text.setPosition(bounds.left + 8.f,
                         bounds.top + 8.f);
        window.draw(text);
    }

    for (std::size_t i = 0; i < ui_state.actor_buttons.size(); ++i) {
        const sf::FloatRect& bounds = ui_state.actor_buttons[i];
        state::Pawn* actor = nullptr; //lactor_for_button(i);
        const bool available = true;//  has_actor_actions(actor);
        const bool selected = actor == ui_state.selected_pawn;
        sf::RectangleShape shape({bounds.width, bounds.height});
        shape.setPosition({bounds.left, bounds.top});
        shape.setFillColor(!available
            ? sf::Color(120, 120, 120)
            : selected ? sf::Color(60, 110, 175) : sf::Color(65, 75, 90));
        shape.setOutlineThickness(1.f);
        shape.setOutlineColor(sf::Color::Black);
        window.draw(shape);

        sf::Text text(ACTOR_LABELS[i], font);
        text.setCharacterSize(24);
        text.setFillColor(sf::Color::White);
        text.setPosition(bounds.left + 8.f, bounds.top + 8.f);
        window.draw(text);
    }

    sf::RectangleShape end_turn({ui_state.end_turn_button.width, ui_state.end_turn_button.height});
    end_turn.setPosition({ui_state.end_turn_button.left, ui_state.end_turn_button.top});
    end_turn.setFillColor(sf::Color(120, 75, 65));
    end_turn.setOutlineThickness(1.f);
    end_turn.setOutlineColor(sf::Color::Black);
    window.draw(end_turn);

    sf::Text end_turn_text("Fin du tour", font);
    end_turn_text.setCharacterSize(24);
    end_turn_text.setFillColor(sf::Color::White);
    end_turn_text.setPosition(ui_state.end_turn_button.left + 8.f,ui_state.end_turn_button.top + 8.f);
    window.draw(end_turn_text);

    sf::Text status(ui_state.message, font);
    status.setCharacterSize(24);
    status.setFillColor(sf::Color::Black);
    status.setPosition(ACTION_BUTTON_X, STATUS_Y);
    window.draw(status);
}

void UILayer::draw_highlights(sf::RenderWindow& window, UIState& ui_state) {
    if (!ui_state.selected_type || !ui_state.selected_pawn) {
        return;
    }

    sf::CircleShape selected_ring(SIZE_PAWN + 5.f);
    selected_ring.setOrigin({SIZE_PAWN + 5.f,SIZE_PAWN + 5.f});
    selected_ring.setPosition(Transformator::hex_to_pixel(ui_state.selected_pawn->get_position()));
    selected_ring.setFillColor(sf::Color::Transparent);
    selected_ring.setOutlineThickness(3.f);
    selected_ring.setOutlineColor(sf::Color(40, 100, 235));
    window.draw(selected_ring);

    const auto draw_pawn_target = [&window](state::Pawn* pawn,
                                                  sf::Color color) {
        if (!pawn) return;
        const float radius = SIZE_PAWN + 7.f;
        sf::CircleShape target(radius);
        target.setOrigin({radius, radius});
        target.setPosition(Transformator::hex_to_pixel(pawn->get_position()));
        target.setFillColor(sf::Color::Transparent);
        target.setOutlineThickness(5.f);
        target.setOutlineColor(color);
        window.draw(target);
    };

    for (const auto& action : ui_state.selected_actions) {
        if (const auto move =
                std::dynamic_pointer_cast<GameEngine::MoveAction>(action)) {
            sf::CircleShape destination(render::SIZE_HEXA, 6);
            destination.setOrigin({render::SIZE_HEXA, render::SIZE_HEXA});
            destination.setPosition(render::Transformator::hex_to_pixel(
                move->get_destination()));
            destination.setFillColor(sf::Color(255, 215, 0, 70));
            destination.setOutlineThickness(4.f);
            destination.setOutlineColor(sf::Color(235, 165, 0));
            window.draw(destination);
        }

        else if (const auto attack =
                       std::dynamic_pointer_cast<GameEngine::AttackAction>(
                           action)) {
            draw_pawn_target(attack->get_target(), sf::Color(220, 45, 45));
        }

        else if (const auto heal =
                       std::dynamic_pointer_cast<GameEngine::HealAction>(
                           action)) {
            draw_pawn_target(heal->target, sf::Color(40, 170, 80));
        }

        else if (const auto revive =
                       std::dynamic_pointer_cast<GameEngine::ReviveAction>(
                           action)) {
            draw_pawn_target(revive->target, sf::Color(135, 80, 190));
        }

        else if (const auto cast= std::dynamic_pointer_cast<GameEngine::CastAction>(action)) {
            if (const auto heal_spell = dynamic_cast<GameEngine::Heal*>(cast->get_spell())) {
                draw_pawn_target(heal_spell->target, sf::Color(40, 170, 80));
            }

            else if (const auto resurrection = dynamic_cast<GameEngine::Resurrection*>(cast->get_spell())) {
                draw_pawn_target(
                    resurrection->target, sf::Color(135, 80, 190));
            }

            else if (const auto telekinesis = dynamic_cast<GameEngine::Telekinesis*>(cast->get_spell())) {
                sf::CircleShape destination(render::SIZE_HEXA, 6);
                destination.setOrigin(
                    {render::SIZE_HEXA, render::SIZE_HEXA});
                destination.setPosition(
                    render::Transformator::hex_to_pixel(
                        telekinesis->destination));
                destination.setFillColor(sf::Color(50, 180, 190, 70));
                destination.setOutlineThickness(4.f);
                destination.setOutlineColor(sf::Color(30, 145, 160));
                window.draw(destination);
            }
        }
    }
}