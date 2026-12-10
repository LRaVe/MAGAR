#include <boost/test/unit_test.hpp>

#include "../../src/shared/state/GameState.h"


BOOST_AUTO_TEST_CASE(GameState_initial_state)
{
    state::GameState game_state;

    BOOST_CHECK_EQUAL(game_state.get_turn(), 0);
    BOOST_CHECK_EQUAL(game_state.get_players().size(), 4);
    BOOST_CHECK(game_state.get_players().front().is_ai_controlled());
    BOOST_CHECK(!game_state.get_players()[1].is_ai_controlled());
}

BOOST_AUTO_TEST_CASE(GameState_initial_players)
{
    state::GameState game_state;
    auto players = game_state.get_players();

    BOOST_CHECK_EQUAL(players.size(), 4);
    for (auto& player : players) {
        BOOST_CHECK_EQUAL(
            player.get_warrior().get_place(),
            state::Place::Camp
        );
        BOOST_CHECK_EQUAL(
            player.get_sorcerer().get_place(),
            state::Place::Camp
        );
    }
}

BOOST_AUTO_TEST_CASE(GameState_current_player)
{
    state::GameState game_state;
    state::Player& current_player = game_state.get_current_player();

    BOOST_CHECK_EQUAL(
        current_player.get_warrior().get_place(),
        state::Place::Camp
    );
    BOOST_CHECK_EQUAL(
        current_player.get_sorcerer().get_place(),
        state::Place::Camp
    );
    BOOST_CHECK_EQUAL(
        &current_player,
        &game_state.get_current_player()
    );
}

BOOST_AUTO_TEST_CASE(GameState_add_player)
{
    state::GameState game_state;
    const std::size_t initial_size = game_state.get_players().size();

    game_state.add_player(
        state::Color::Red,
        state::Position(10, 10),
        state::Position(10, 11)
    );

    auto players = game_state.get_players();
    BOOST_REQUIRE_EQUAL(players.size(), initial_size + 1);
    BOOST_CHECK_EQUAL(
        players.back().get_warrior().get_place(),
        state::Place::Camp
    );
    BOOST_CHECK_EQUAL(
        players.back().get_sorcerer().get_place(),
        state::Place::Camp
    );
}

BOOST_AUTO_TEST_CASE(GameState_board)
{
    state::GameState game_state;
    state::Board& board = game_state.get_board();

    BOOST_CHECK_EQUAL(&board, &game_state.get_board());
}



BOOST_AUTO_TEST_CASE(GameState_initial_pawn_positions)
{
    state::GameState game_state;

    const auto stone_position = game_state.get_stone().get_position();
    const auto dragon_position = game_state.get_dragon().get_position();

    BOOST_CHECK_EQUAL(stone_position.q, 0);
    BOOST_CHECK_EQUAL(stone_position.r, 0);
    BOOST_CHECK_EQUAL(dragon_position.q, 0);
    BOOST_CHECK_EQUAL(dragon_position.r, 0);
}

BOOST_AUTO_TEST_CASE(GameState_destruction)
{
    BOOST_CHECK_NO_THROW({
        state::GameState game_state;
        game_state.add_player(
            state::Color::Red,
            state::Position(10, 10),
            state::Position(10, 11)
        );
    });
}


BOOST_AUTO_TEST_CASE(GameState_dice_draw)
{
    state::GameState game_state;
    auto dice_draw=game_state.get_draw_dice().get_draw();
    BOOST_CHECK_EQUAL(dice_draw.size(),3);
}

BOOST_AUTO_TEST_CASE(GameState_next_turn)
{
    state::GameState game_state;
    int initial_turn=game_state.get_turn();
    game_state.next_turn();
    BOOST_CHECK_EQUAL(game_state.get_turn(),initial_turn+1);
    BOOST_CHECK_EQUAL(&game_state.get_current_player(),&game_state.get_players()[1]);
    
    state::GameState game_state2;
    game_state2.get_players().clear();
    BOOST_CHECK_NO_THROW(game_state2.next_turn());
}

BOOST_AUTO_TEST_CASE(GameState_is_someone_at_test)
{
    state::GameState state;
    state.get_dragon().set_position(state::Position(1,1));
    BOOST_CHECK(state.is_someone_at(state::Position(1,1)));

    state.get_dragon().set_position(state::Position(0,0));
    BOOST_CHECK(!state.is_someone_at(state::Position(2,2)));

    auto& warrior = state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(1,2));
    BOOST_CHECK(state.is_someone_at(state::Position(1,2)));

    warrior.set_position(state::Position(3,3));
    auto& sorcerer = state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2,1));
    BOOST_CHECK(state.is_someone_at(state::Position(2,1)));
}

BOOST_AUTO_TEST_CASE(GameState_set_draw_test)
{
    state::GameState state;
    const std::vector<state::Dice> expected{state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::SORCERER
    };

    state.set_draw(expected);

    const auto actual = state.get_draw_dice().get_draw();
    BOOST_REQUIRE_EQUAL(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        BOOST_CHECK_EQUAL(actual[i], expected[i]);
    }
}