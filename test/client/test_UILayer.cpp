#include <boost/test/unit_test.hpp>

#include <chrono>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <system_error>

#include "../../src/client/render/Highlight.h"
#include "../../src/client/render/UIState.h"
#include "../../src/client/render/UILayer.h"
#include "../../src/shared/state/GameState.h"

namespace {

class EmptyWorkingDirectory {
public:
    EmptyWorkingDirectory()
        : previous_(std::filesystem::current_path()),
          path_(std::filesystem::temp_directory_path() /
                ("magar-uilayer-" + std::to_string(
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

BOOST_AUTO_TEST_CASE(UILayer_loads_font_and_renders_all_button_states)
{
    render::UILayer ui_layer;
    render::UIState ui_state;
    state::GameState game_state;
    sf::RenderWindow window(
        sf::VideoMode(1000, 800),
        "UILayer test",
        sf::Style::None);
    window.setVisible(false);

    BOOST_CHECK_GT(ui_layer.font.getInfo().family.size(), 0u);

    for (std::size_t i = 0; i < ui_state.action_buttons.size(); ++i) {
        ui_state.action_buttons[i].available = true;
        ui_state.action_buttons[i].selected = (i % 2 == 0);
    }
    for (std::size_t i = 0; i < ui_state.actor_buttons.size(); ++i) {
        ui_state.actor_buttons[i].available = (i != 1);
        ui_state.actor_buttons[i].selected = (i == 2);
    }
    ui_state.end_turn_button.available = false;
    ui_state.end_turn_button.selected = true;
    ui_state.message = "Etat de test";

    window.clear();
    BOOST_CHECK_NO_THROW(ui_layer.render(window, ui_state));
    window.display();

    ui_state.selected_pawn = &game_state.get_current_player().get_warrior();
    ui_state.selected_position = sf::Vector2f(10.f, 20.f);
    ui_state.highlights.emplace_back(
        sf::Vector2f(30.f, 40.f), true, render::MoveHighlight);
    ui_state.highlights.emplace_back(
        sf::Vector2f(50.f, 60.f), false, render::AttackHighlight);

    window.clear();
    BOOST_CHECK_NO_THROW(ui_layer.render(window, ui_state));
    window.display();
}

BOOST_AUTO_TEST_CASE(UILayer_reports_a_missing_font)
{
    std::ostringstream errors;
    ScopedCerrRedirect redirect(errors.rdbuf());
    {
        EmptyWorkingDirectory empty_directory;
        render::UILayer ui_layer;
    }

    BOOST_CHECK_NE(errors.str().find("Police not found"), std::string::npos);
}