#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "../../src/shared/state/Board.h"
#include "../../src/shared/state/CenterTile.h"
#include "../../src/shared/state/ClassicTile.h"
#include "../../src/shared/state/StarTile.h"
#include "../../src/shared/state/Position.h"

std::vector<state::Position> get_circle_tile_list(int radius, int center);
std::vector<state::Position> get_circle_tile_list(int radius);

BOOST_AUTO_TEST_CASE(Board_compilation_test)
{
    state::Board board;
    (void)board;
    BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(Board_initializes_center_tile)
{
    state::Board board;

    std::shared_ptr<state::Tile> tile =
        board.get_tile_from(state::Position(0, 0));

    BOOST_REQUIRE(tile);
    BOOST_CHECK(dynamic_cast<state::CenterTile*>(tile.get()));
    BOOST_CHECK_EQUAL(tile->get_position().q, 0);
    BOOST_CHECK_EQUAL(tile->get_position().r, 0);
}


BOOST_AUTO_TEST_CASE(Board_get_circle_tile_list_applies_offset)
{
    const std::vector<state::Position> positions =
        get_circle_tile_list(1, 2);

    BOOST_REQUIRE_EQUAL(positions.size(), 7);

    const bool contains_center =
        std::any_of(positions.begin(), positions.end(),
            [](const state::Position& position) {
                return position.q == 2 && position.r == 2;
            });

    BOOST_CHECK(contains_center);

    for (const state::Position& position : positions) {
        const int distance = std::max({
            std::abs(position.q - 2),
            std::abs(position.r - 2),
            std::abs((position.q - 2) + (position.r - 2))
        });
        BOOST_CHECK_LE(distance, 1);
    }
}

BOOST_AUTO_TEST_CASE(Board_get_circle_tile_list_handles_zero_and_negative_radius)
{
    const std::vector<state::Position> radius_zero =
        get_circle_tile_list(0);
    BOOST_REQUIRE_EQUAL(radius_zero.size(), 1);
    BOOST_CHECK(radius_zero.front() == state::Position(0, 0));

    const std::vector<state::Position> negative_radius =
        get_circle_tile_list(-1);
    BOOST_CHECK(negative_radius.empty());

    const std::vector<state::Position> offset_negative_radius =
        get_circle_tile_list(-1, 3);
    BOOST_CHECK(offset_negative_radius.empty());
}

BOOST_AUTO_TEST_CASE(Board_get_tiles_returns_only_present_tiles)
{
    const state::Board board;
    const std::vector<std::shared_ptr<state::Tile>> tiles =
        board.get_tiles();

    BOOST_REQUIRE(!tiles.empty());

    for (const std::shared_ptr<state::Tile>& tile : tiles) {
        BOOST_REQUIRE(tile);
        BOOST_CHECK(tile->get_position().q >= -5);
        BOOST_CHECK(tile->get_position().q <= 5);
        BOOST_CHECK(tile->get_position().r >= -5);
        BOOST_CHECK(tile->get_position().r <= 5);
    }
}

BOOST_AUTO_TEST_CASE(Board_get_tiles_skips_empty_tiles)
{
    state::Board board;
    const state::Position removed_position(1, -1);
    const std::size_t initial_tile_count = board.get_tiles().size();

    board.set_tile_at(removed_position, nullptr);
    const std::vector<std::shared_ptr<state::Tile>> tiles =
        board.get_tiles();

    BOOST_REQUIRE_EQUAL(tiles.size(), initial_tile_count - 1);
    for (const std::shared_ptr<state::Tile>& tile : tiles) {
        BOOST_REQUIRE(tile);
        BOOST_CHECK(!(tile->get_position() == removed_position));
    }
}

BOOST_AUTO_TEST_CASE(Board_camp_info_for_all_colors)
{
    const auto& red = state::Board::camp_info_for(state::Color::Red);
    const auto& blue = state::Board::camp_info_for(state::Color::Blue);
    const auto& green = state::Board::camp_info_for(state::Color::Green);
    const auto& yellow = state::Board::camp_info_for(state::Color::Yellow);

    BOOST_CHECK(red.cell == state::Position(-6, 0));
    BOOST_CHECK(red.entries[3] == state::Position(-2, -3));
    BOOST_CHECK(blue.cell == state::Position(6, -6));
    BOOST_CHECK(blue.entries[3] == state::Position(5, -2));
    BOOST_CHECK(green.cell == state::Position(-6, 6));
    BOOST_CHECK(green.entries[3] == state::Position(-5, 4));
    BOOST_CHECK(yellow.cell == state::Position(6, 0));
    BOOST_CHECK(yellow.entries[3] == state::Position(1, 4));

    BOOST_CHECK_THROW(
        state::Board::camp_info_for(static_cast<state::Color>(-1)),
        std::invalid_argument);
}

BOOST_AUTO_TEST_CASE(Board_camp_color_at_all_camps_and_non_camp)
{
    BOOST_CHECK(state::Board::camp_color_at(state::Position(-6, 0))
        == state::Color::Red);
    BOOST_CHECK(state::Board::camp_color_at(state::Position(6, -6))
        == state::Color::Blue);
    BOOST_CHECK(state::Board::camp_color_at(state::Position(-6, 6))
        == state::Color::Green);
    BOOST_CHECK(state::Board::camp_color_at(state::Position(6, 0))
        == state::Color::Yellow);
    BOOST_CHECK(!state::Board::camp_color_at(state::Position(0, 0)));
}

BOOST_AUTO_TEST_CASE(Board_is_camp_entry_for_all_colors)
{
    BOOST_CHECK(state::Board::is_camp_entry(
        state::Color::Red, state::Position(-2, -3)));
    BOOST_CHECK(state::Board::is_camp_entry(
        state::Color::Blue, state::Position(5, -2)));
    BOOST_CHECK(state::Board::is_camp_entry(
        state::Color::Green, state::Position(-5, 4)));
    BOOST_CHECK(state::Board::is_camp_entry(
        state::Color::Yellow, state::Position(1, 4)));

    BOOST_CHECK(!state::Board::is_camp_entry(
        state::Color::Red, state::Position(1, 0)));
    BOOST_CHECK_THROW(
        state::Board::is_camp_entry(
            static_cast<state::Color>(-1), state::Position(0, 0)),
        std::invalid_argument);
}

BOOST_AUTO_TEST_CASE(Board_is_on_board_checks_radius)
{
    state::Position inside(3, -2);
    state::Position on_edge(5, 0);
    state::Position outside(6, 0);

    BOOST_CHECK(state::Board::is_on_board(inside));
    BOOST_CHECK(state::Board::is_on_board(on_edge));
    BOOST_CHECK(!state::Board::is_on_board(outside));
}

BOOST_AUTO_TEST_CASE(Board_get_tile_pos_not_in_radius_returns_nullptr)
{
    state::Board board;
    const state::Position out_of_bounds(6,0);
    BOOST_CHECK(!board.get_tile_from(out_of_bounds));
}

BOOST_AUTO_TEST_CASE(Board_stores_and_retrieves_tile)
{
    state::Board board;
    const state::Position position(1, -1);

    board.set_tile_at(
        position,
        std::make_shared<state::ClassicTile>(position));

    std::shared_ptr<state::Tile> tile = board.get_tile_from(position);

    BOOST_REQUIRE(tile);
    BOOST_CHECK(dynamic_cast<state::ClassicTile*>(tile.get()));
    BOOST_CHECK_EQUAL(tile->get_position().q, 1);
    BOOST_CHECK_EQUAL(tile->get_position().r, -1);
}
