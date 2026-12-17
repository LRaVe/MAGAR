#include <boost/test/unit_test.hpp>

#include "../../src/client/render/PawnLayer.h"
#include "../../src/shared/state/GameState.h"

BOOST_AUTO_TEST_CASE(PawnLayer_loads_all_textures)
{
    render::PawnLayer pawn_layer;

    BOOST_CHECK_GT(pawn_layer.dragon_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.stone_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.mage_red_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.warrior_red_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.mage_blue_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.warrior_blue_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.mage_green_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.warrior_green_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.mage_yellow_texture.getSize().x, 0u);
    BOOST_CHECK_GT(pawn_layer.warrior_yellow_texture.getSize().x, 0u);
}

BOOST_AUTO_TEST_CASE(PawnLayer_renders_all_pawns_and_stone_states)
{
    render::PawnLayer pawn_layer;
    state::GameState game_state;
    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "PawnLayer test",
        sf::Style::None);
    window.setVisible(false);

    const state::Place places[] = {
        state::Place::Arena,
        state::Place::Camp,
        state::Place::Hospital,
        state::Place::Cimetery
    };
    auto& players = game_state.get_players();
    for (std::size_t i = 0; i < players.size(); ++i) {
        players[i].get_warrior().set_place(places[i]);
        players[i].get_sorcerer().set_place(places[(i + 1) % 4]);
    }

    game_state.add_player(
        static_cast<state::Color>(99),
        state::Position(2, 0),
        state::Position(2, 0));

    window.clear();
    BOOST_CHECK_NO_THROW(pawn_layer.render(window, game_state));
    window.display();

    game_state.get_stone().set_position(state::Position(3, -2));
    window.clear();
    BOOST_CHECK_NO_THROW(pawn_layer.render(window, game_state));
    window.display();
}
