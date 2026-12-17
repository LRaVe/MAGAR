#include <boost/test/unit_test.hpp>

#include <chrono>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <system_error>

#include "../../src/client/render/DiceLayer.h"
#include "../../src/shared/state/GameState.h"

namespace {

class EmptyDirectory {
public:
    EmptyDirectory()
        : path_(std::filesystem::temp_directory_path() /
                ("magar-dicelayer-" + std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())))
    {
        std::filesystem::create_directory(path_);
    }

    ~EmptyDirectory()
    {
        std::error_code error;
        std::filesystem::remove(path_, error);
    }

    const std::filesystem::path& path() const
    {
        return path_;
    }

private:
    std::filesystem::path path_;
};

class ScopedCurrentPath {
public:
    explicit ScopedCurrentPath(const std::filesystem::path& path)
        : previous_(std::filesystem::current_path())
    {
        std::filesystem::current_path(path);
    }

    ~ScopedCurrentPath()
    {
        std::error_code error;
        std::filesystem::current_path(previous_, error);
    }

private:
    std::filesystem::path previous_;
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

BOOST_AUTO_TEST_CASE(DiceLayer_loads_textures_and_renders_all_dice_faces)
{
    render::DiceLayer dice_layer;
    state::GameState game_state;
    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "DiceLayer test",
        sf::Style::None);
    window.setVisible(false);

    BOOST_CHECK_GT(dice_layer.G_texture.getSize().x, 0u);
    BOOST_CHECK_GT(dice_layer.M_texture.getSize().x, 0u);
    BOOST_CHECK_GT(dice_layer.T_texture.getSize().x, 0u);

    game_state.set_draw({
        state::Dice::WARRIOR,
        state::Dice::SORCERER,
        state::Dice::TRISKELL,
        static_cast<state::Dice>(-1)
    });

    window.clear();
    BOOST_CHECK_NO_THROW(dice_layer.render(window, game_state));
    window.display();
}

BOOST_AUTO_TEST_CASE(DiceLayer_renders_an_empty_draw)
{
    render::DiceLayer dice_layer;
    state::GameState game_state;
    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "DiceLayer empty test",
        sf::Style::None);
    window.setVisible(false);
    game_state.set_draw({});

    window.clear();
    BOOST_CHECK_NO_THROW(dice_layer.render(window, game_state));
    window.display();
}

BOOST_AUTO_TEST_CASE(DiceLayer_reports_missing_textures)
{
    EmptyDirectory empty_directory;
    std::ostringstream errors;

    {
        ScopedCurrentPath current_path(empty_directory.path());
        ScopedCerrRedirect redirect(errors.rdbuf());
        render::DiceLayer dice_layer;
    }

    const std::string message = "Error: Could not load image!";
    std::size_t count = 0;
    for (std::size_t position = errors.str().find(message);
         position != std::string::npos;
         position = errors.str().find(message, position + message.size())) {
        ++count;
    }
    BOOST_CHECK_EQUAL(count, 3u);
}