#include "render/Transformator.h"

#include <cmath>

#include "state/Board.h"
#include "state/Pawn.h"
#include "state/Place.h"
#include "state/PlayablePawn.h"
#include "state/Position.h"
using namespace render;

#include <SFML/System/String.hpp>
#include <SFML/Graphics/Color.hpp>
#include "render/constant.hpp"

sf::Color Transformator::to_sf_color(state::Color color)
{
    sf::Color result;
    switch (color)
    {
    case state::Color::Red:
        result = sf::Color::Red;
        break;
    case state::Color::Blue:
        result = sf::Color::Blue;
        break;
    case state::Color::Green:
        result = sf::Color::Green;
        break;
    case state::Color::Yellow:
        result = sf::Color::Yellow;
        break;
    }
    return result;
}


sf::String Transformator::to_sf_string(state::Color color)
{
    sf::String result;
    switch (color)
    {
    case state::Color::Red:
        result = sf::String("Red");
        break;
    case state::Color::Blue:
        result = sf::String("Blue");
        break;
    case state::Color::Green:
        result = sf::String("Green");
        break;
    case state::Color::Yellow:
        result = sf::String("Yellow");
        break;
    }
    return result;
}

std::string Transformator::to_string(state::Color color)
{
    std::string result;
    switch (color)
    {
    case state::Color::Red:
        result = sf::String("red");
        break;
    case state::Color::Blue:
        result = sf::String("blue");
        break;
    case state::Color::Green:
        result = sf::String("green");
        break;
    case state::Color::Yellow:
        result = sf::String("yellow");
        break;
    }
    return result;
}

sf::Vector2f Transformator::hex_to_pixel(const state::Position& pos) {
    auto x = static_cast<float>(sqrt(3) * pos.q + std::sqrt(3) / 2 * pos.r);
    auto y = static_cast<float>(3. / 2 * pos.r);
    x = x * SIZE_HEXA;
    y = y * SIZE_HEXA;
    return {x,y};
}

sf::Vector2f Transformator::pawn_to_pixel(state::Pawn& pawn) {
        if (state::PlayablePawn* playable = pawn.as_playable()) {
            return Transformator::playable_pawn_to_pixel(*playable);
        }
        return hex_to_pixel(pawn.get_position());
}

sf::Vector2f Transformator::get_position_from(std::array<Placement, 4> ALL_PLACEMENT, state::Color pawn_color) {
    sf::Vector2f pos;
    for (auto camp : ALL_PLACEMENT) {
        if (pawn_color == camp.color) {
            pos =  camp.position;
        }
    }
    return pos;
}

sf::Vector2f Transformator::playable_pawn_to_pixel(state::PlayablePawn& playable_pawn) {
    sf::Vector2f  pawn_positon;
    switch (playable_pawn.get_place()) {
    case state::Place::Arena :
        pawn_positon = hex_to_pixel(playable_pawn.get_position());
        break;
    case state::Place::Camp:
        pawn_positon = get_position_from(ALL_CAMP_PLACEMENT,playable_pawn.get_color()) ;
        break;
    case state::Place::Hospital:
        pawn_positon = get_position_from(ALL_HOSPITAL_PLACEMENT,playable_pawn.get_color());
        break;
    case state::Place::Cimetery:
        pawn_positon = get_position_from(ALL_CEMETERY_PLACEMENT,playable_pawn.get_color());
        break;
    }
    return pawn_positon;
}

sf::Vector2f Transformator::zone_center(state::Color color, state::Place place) {
    const std::array<Placement, 4>* all = nullptr;
    switch (place) {
    case state::Place::Camp:     all = &ALL_CAMP_PLACEMENT; break;
    case state::Place::Hospital: all = &ALL_HOSPITAL_PLACEMENT; break;
    case state::Place::Cimetery: all = &ALL_CEMETERY_PLACEMENT; break;
    default: return {0.f, 0.f};
    }
    for (const auto& p : *all)
        if (p.color == color) return p.position;
    return {0.f, 0.f};
}

sf::Vector2f Transformator::cell_to_pixel(const state::Position& pos) {
    if (auto camp = state::Board::camp_color_at(pos))
        return zone_center(*camp, state::Place::Camp);
    return hex_to_pixel(pos);
}
