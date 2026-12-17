#include <boost/test/unit_test.hpp>

#include <memory>

#include "../../src/client/render/BoardLayer.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/Tile.h"

namespace {

class UnclassifiedTile : public state::Tile {
public:
    explicit UnclassifiedTile(const state::Position& position)
        : Tile(position)
    {
    }
};

}

BOOST_AUTO_TEST_CASE(BoardLayer_loads_textures)
{
    render::BoardLayer board_layer;

    BOOST_CHECK_GT(board_layer.center_texture.getSize().x, 0u);
    BOOST_CHECK_GT(board_layer.nest_texture.getSize().x, 0u);
    BOOST_CHECK_GT(board_layer.classic_texture.getSize().x, 0u);
    BOOST_CHECK_GT(board_layer.star_texture.getSize().x, 0u);
    BOOST_CHECK_GT(board_layer.camp_texture.getSize().x, 0u);
    BOOST_CHECK_GT(board_layer.cemetery_texture.getSize().x, 0u);
    BOOST_CHECK_GT(board_layer.hospital_texture.getSize().x, 0u);
}

BOOST_AUTO_TEST_CASE(BoardLayer_renders_board_and_places)
{
    render::BoardLayer board_layer;
    state::GameState game_state;
    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "BoardLayer test",
        sf::Style::None);
    window.setVisible(false);

    game_state.get_board().set_tile_at(
        state::Position(0, 1),
        std::make_shared<UnclassifiedTile>(state::Position(0, 1)));

    window.clear();
    BOOST_CHECK_NO_THROW(board_layer.render(window, game_state));
    window.display();
}
