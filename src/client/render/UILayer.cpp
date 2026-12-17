#include "render/UILayer.h"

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
    for (Button& b : ui_state.action_buttons) draw_button(window, b);
    for (Button& b : ui_state.actor_buttons)  draw_button(window, b);
    draw_button(window, ui_state.end_turn_button);

    sf::Text status(ui_state.message, font);
    status.setCharacterSize(24);
    status.setFillColor(sf::Color::Black);
    status.setPosition(ACTION_BUTTON_X, STATUS_Y);
    window.draw(status);
}

void UILayer::draw_button(sf::RenderWindow& window, Button& button) {
    const sf::FloatRect& bounds = button.bounds;
    sf::RectangleShape shape({bounds.width, bounds.height});
    shape.setPosition({bounds.left, bounds.top});
    shape.setFillColor(sf::Color{button_color(button)});
    shape.setOutlineThickness(1.f);
    shape.setOutlineColor(sf::Color::Black);
    window.draw(shape);

    sf::Text text(button.label, font);
    text.setCharacterSize(24);
    text.setFillColor(sf::Color::White);
    text.setPosition(bounds.left + 8.f,bounds.top + 8.f);
    window.draw(text);
}

sf::Color UILayer::button_color(Button& button) {
    if (!button.available) return {120, 120, 120,170};
    return button.selected ? sf::Color(188, 0, 0, 150) : sf::Color(188, 0, 0, 255);
}

void UILayer::draw_highlights(sf::RenderWindow& window, UIState& ui_state) {
    if (ui_state.selected_position) {
        sf::CircleShape selected_ring(SIZE_PAWN + 5.f);
        selected_ring.setOrigin({SIZE_PAWN + 5.f,SIZE_PAWN + 5.f});
        selected_ring.setPosition(Transformator::pawn_to_pixel(*ui_state.selected_pawn));
        selected_ring.setFillColor(sf::Color::Transparent);
        selected_ring.setOutlineThickness(3.f);
        selected_ring.setOutlineColor(sf::Color(80, 0, 170));
        window.draw(selected_ring);
    }

    for (auto& highlight : ui_state.highlights) {
        highlight.draw(window);
    }
}