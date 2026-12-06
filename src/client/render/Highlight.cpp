#include "render/Highlight.h"

#include "constant.hpp"
#include "Transformator.h"
using namespace render;

Highlight::Highlight(sf::Vector2f center, bool is_cell, HighlightStyle highlight_style) : center(center), is_cell(is_cell), style(highlight_style) {

}

Highlight::~Highlight() = default;

void Highlight::draw(sf::RenderWindow& window) {
    const sf::Color color = style_color(style);
    if (is_cell) {
        sf::CircleShape destination(render::SIZE_HEXA, 6);
        destination.setOrigin({render::SIZE_HEXA, render::SIZE_HEXA});
        destination.setPosition(center);
        destination.setFillColor(sf::Color(255, 215, 0, 70));
        destination.setOutlineThickness(4.f);
        destination.setOutlineColor(sf::Color(235, 165, 0));
        window.draw(destination);
    }
    else {
        sf::CircleShape selected_ring(SIZE_PAWN + 5.f);
        selected_ring.setOrigin({SIZE_PAWN + 5.f,SIZE_PAWN + 5.f});
        selected_ring.setPosition(center);
        selected_ring.setFillColor(sf::Color::Transparent);
        selected_ring.setOutlineThickness(3.f);
        selected_ring.setOutlineColor(sf::Color(80, 0, 170));
        window.draw(selected_ring);
    }
}

sf::Color Highlight::style_color(HighlightStyle style) {
    if (style == HighlightStyle::MoveHighlight || style == HighlightStyle::TelekinesisHighlight) {
        return {255, 215, 0, 70};
    }
    return {80, 0, 170};
}
