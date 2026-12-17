#include <boost/test/unit_test.hpp>

#include <chrono>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <system_error>

#include "../../src/client/render/TurnLayer.h"
#include "../../src/shared/state/GameState.h"

namespace {

class EmptyWorkingDirectory {
public:
    EmptyWorkingDirectory()
        : previous_(std::filesystem::current_path()),
          path_(std::filesystem::temp_directory_path() /
                ("magar-turnlayer-" + std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())))
    {
        std::filesystem::create_directory(path_);
        std::filesystem::current_path(path_);
    }

    ~EmptyWorkingDirectory()
    {
        std::error_code error;
        std::filesystem::current_path(previous_, error);
        std::filesystem::remove(path_, error);
    }

private:
    std::filesystem::path previous_;
    std::filesystem::path path_;
};

class ScopedCerrRedirect {
public:
    explicit ScopedCerrRedirect(std::streambuf* destination)
        : previous_(std::cerr.rdbuf(destination))
    {
    }

    ~ScopedCerrRedirect()
    {
        std::cerr.rdbuf(previous_);
    }

private:
    std::streambuf* previous_;
};

}

BOOST_AUTO_TEST_CASE(TurnLayer_renders_turns_for_every_player_color)
{
    render::TurnLayer turn_layer;
    state::GameState game_state;
    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "TurnLayer test",
        sf::Style::None);
    window.setVisible(false);

    BOOST_CHECK_GT(turn_layer.title_font.getInfo().family.size(), 0u);
    for (int turn = 0; turn < 4; ++turn) {
        BOOST_CHECK_EQUAL(game_state.get_turn(), turn);
        window.clear();
        BOOST_CHECK_NO_THROW(turn_layer.render(window, game_state));
        window.display();
        game_state.next_turn();
    }
}

BOOST_AUTO_TEST_CASE(TurnLayer_reports_a_missing_font)
{
    std::ostringstream errors;
    ScopedCerrRedirect redirect(errors.rdbuf());
    {
        EmptyWorkingDirectory empty_directory;
        render::TurnLayer turn_layer;
    }

    BOOST_CHECK_NE(errors.str().find("Police not found"), std::string::npos);
}
