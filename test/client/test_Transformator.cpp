#include <boost/test/unit_test.hpp>

#include <cmath>

#include "../../src/client/render/Transformator.h"
#include "../../src/shared/state/Stone.h"
#include "../../src/shared/state/Warrior.h"

BOOST_AUTO_TEST_CASE(Transformator_converts_all_colors)
{
    const state::Color colors[] = {
        state::Color::Red,
        state::Color::Blue,
        state::Color::Green,
        state::Color::Yellow
    };
    const sf::Color sf_colors[] = {
        sf::Color::Red,
        sf::Color::Blue,
        sf::Color::Green,
        sf::Color::Yellow
    };
    const char* names[] = {"Red", "Blue", "Green", "Yellow"};
    const char* lower_names[] = {"red", "blue", "green", "yellow"};

    for (std::size_t i = 0; i < 4; ++i) {
        BOOST_CHECK( render::Transformator::to_sf_color(colors[i]) == sf_colors[i]);
        BOOST_CHECK_EQUAL(
            render::Transformator::to_sf_string(colors[i]).toAnsiString(),
            names[i]);
        BOOST_CHECK_EQUAL(
            render::Transformator::to_string(colors[i]),
            lower_names[i]);
    }

    const auto invalid_color = static_cast<state::Color>(99);
    BOOST_CHECK(
        render::Transformator::to_sf_color(invalid_color) == sf::Color());
    BOOST_CHECK(
        render::Transformator::to_sf_string(invalid_color).isEmpty());
    BOOST_CHECK(render::Transformator::to_string(invalid_color).empty());
}

BOOST_AUTO_TEST_CASE(Transformator_converts_positions_and_pawns)
{
    const state::Position position(2, -1);
    const sf::Vector2f expected_hex = render::Transformator::hex_to_pixel(position);

    BOOST_CHECK_EQUAL(expected_hex.x, 35.f * 1.5f * std::sqrt(3.f));
    BOOST_CHECK_EQUAL(expected_hex.y, -52.5f);

    state::Stone stone(position);
    const sf::Vector2f stone_position = render::Transformator::pawn_to_pixel(stone);
    BOOST_CHECK_EQUAL(stone_position.x, expected_hex.x);
    BOOST_CHECK_EQUAL(stone_position.y, expected_hex.y);

    state::Warrior warrior(state::Color::Red, position);
    const sf::Vector2f warrior_position = render::Transformator::pawn_to_pixel(warrior);
    BOOST_CHECK_EQUAL(warrior_position.x, render::CAMP_RED_PLACEMENT.position.x);
    BOOST_CHECK_EQUAL(warrior_position.y, render::CAMP_RED_PLACEMENT.position.y);

    state::Position red_camp(-6, 0);
    const sf::Vector2f camp_position = render::Transformator::cell_to_pixel(red_camp);
    BOOST_CHECK_EQUAL(camp_position.x, render::CAMP_RED_PLACEMENT.position.x);
    BOOST_CHECK_EQUAL(camp_position.y, render::CAMP_RED_PLACEMENT.position.y);

    const state::Position camp_cells[] = {
        state::Position(-6, 0),
        state::Position(6, -6),
        state::Position(-6, 6),
        state::Position(6, 0)
    };
    for (std::size_t i = 0; i < 4; ++i) {
        const sf::Vector2f actual =
            render::Transformator::cell_to_pixel(camp_cells[i]);
        BOOST_CHECK_EQUAL(actual.x, render::ALL_CAMP_PLACEMENT[i].position.x);
        BOOST_CHECK_EQUAL(actual.y, render::ALL_CAMP_PLACEMENT[i].position.y);
    }

    const sf::Vector2f regular_cell =
        render::Transformator::cell_to_pixel(state::Position(1, 1));
    const sf::Vector2f expected_cell =
        render::Transformator::hex_to_pixel(state::Position(1, 1));
    BOOST_CHECK_EQUAL(regular_cell.x, expected_cell.x);
    BOOST_CHECK_EQUAL(regular_cell.y, expected_cell.y);
}

BOOST_AUTO_TEST_CASE(Transformator_maps_playable_pawns_to_each_zone)
{
    const state::Place places[] = {
        state::Place::Arena,
        state::Place::Camp,
        state::Place::Hospital,
        state::Place::Cimetery
    };
    const std::array<Placement, 4>* placements[] = {
        nullptr,
        &render::ALL_CAMP_PLACEMENT,
        &render::ALL_HOSPITAL_PLACEMENT,
        &render::ALL_CEMETERY_PLACEMENT
    };

    for (std::size_t color_index = 0; color_index < 4; ++color_index) {
        state::Warrior pawn(
            static_cast<state::Color>(color_index),
            state::Position(1, -1));

        for (std::size_t place_index = 0; place_index < 4; ++place_index) {
            pawn.set_place(places[place_index]);
            const sf::Vector2f actual =
                render::Transformator::playable_pawn_to_pixel(pawn);
            if (place_index == 0) {
                const sf::Vector2f expected =
                    render::Transformator::hex_to_pixel(pawn.get_position());
                BOOST_CHECK_EQUAL(actual.x, expected.x);
                BOOST_CHECK_EQUAL(actual.y, expected.y);
            } else {
                BOOST_CHECK_EQUAL(
                    actual.x,
                    (*placements[place_index])[color_index].position.x);
                BOOST_CHECK_EQUAL(
                    actual.y,
                    (*placements[place_index])[color_index].position.y);
            }
        }
    }

    state::Warrior invalid_color_pawn(
        static_cast<state::Color>(99),
        state::Position(0, 0));
    invalid_color_pawn.set_place(state::Place::Camp);
    const sf::Vector2f fallback =
        render::Transformator::playable_pawn_to_pixel(invalid_color_pawn);
    BOOST_CHECK_EQUAL(fallback.x, 0.f);
    BOOST_CHECK_EQUAL(fallback.y, 0.f);

    state::Warrior invalid_place_pawn(state::Color::Red, state::Position(0, 0));
    invalid_place_pawn.set_place(static_cast<state::Place>(99));
    const sf::Vector2f invalid_place =
        render::Transformator::playable_pawn_to_pixel(invalid_place_pawn);
    BOOST_CHECK_EQUAL(invalid_place.x, 0.f);
    BOOST_CHECK_EQUAL(invalid_place.y, 0.f);
}

BOOST_AUTO_TEST_CASE(Transformator_maps_all_zones_and_handles_unknown_values)
{
    const state::Color colors[] = {
        state::Color::Red,
        state::Color::Blue,
        state::Color::Green,
        state::Color::Yellow
    };
    const std::array<Placement, 4>* placements[] = {
        &render::ALL_CAMP_PLACEMENT,
        &render::ALL_HOSPITAL_PLACEMENT,
        &render::ALL_CEMETERY_PLACEMENT
    };
    const state::Place places[] = {
        state::Place::Camp,
        state::Place::Hospital,
        state::Place::Cimetery
    };

    for (std::size_t place_index = 0; place_index < 3; ++place_index) {
        for (std::size_t color_index = 0; color_index < 4; ++color_index) {
            const sf::Vector2f actual =
                render::Transformator::zone_center(
                    colors[color_index],
                    places[place_index]);
            BOOST_CHECK_EQUAL(
                actual.x,
                (*placements[place_index])[color_index].position.x);
            BOOST_CHECK_EQUAL(
                actual.y,
                (*placements[place_index])[color_index].position.y);
        }
    }

    const sf::Vector2f arena =
        render::Transformator::zone_center(state::Color::Red, state::Place::Arena);
    BOOST_CHECK_EQUAL(arena.x, 0.f);
    BOOST_CHECK_EQUAL(arena.y, 0.f);

    const sf::Vector2f invalid_color =
        render::Transformator::zone_center(
            static_cast<state::Color>(99),
            state::Place::Camp);
    BOOST_CHECK_EQUAL(invalid_color.x, 0.f);
    BOOST_CHECK_EQUAL(invalid_color.y, 0.f);
}
