#include <boost/test/unit_test.hpp>

#include <chrono>
#include <thread>

#include "../../src/client/client/Client.h"

BOOST_AUTO_TEST_CASE(Client_processes_random_heuristic_human_and_game_over_frames)
{
    client::Client client;
    client.window.setVisible(false);

    client.run_frame();
    client.engine.get_state().set_draw({});
    std::this_thread::sleep_for(std::chrono::milliseconds(410));
    client.run_frame();
    BOOST_CHECK_EQUAL(client.engine.get_state().get_turn(), 1);

    client.engine.get_state().set_draw({});
    std::this_thread::sleep_for(std::chrono::milliseconds(410));
    client.run_frame();
    BOOST_CHECK_EQUAL(client.engine.get_state().get_turn(), 2);

    client.engine.get_state().set_draw({});
    std::this_thread::sleep_for(std::chrono::milliseconds(410));
    client.run_frame();
    BOOST_CHECK_EQUAL(client.engine.get_state().get_turn(), 3);

    client.run_frame();
    client.engine.get_state().get_stone().set_position(
        state::Board::camp_info_for(state::Color::Red).cell);
    BOOST_CHECK_NO_THROW(client.run_frame());

    client.window.close();
    BOOST_CHECK_NO_THROW(client.run());
}