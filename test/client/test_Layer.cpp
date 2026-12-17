#include <boost/test/unit_test.hpp>

#include <stdexcept>

#include "../../src/client/render/Layer.h"

namespace {

class TestLayer final : public render::Layer {
public:
    void render(sf::RenderWindow&, state::GameState&) override {}
};

}

BOOST_AUTO_TEST_CASE(Layer_lifecycle_and_texture_loading)
{
    TestLayer layer;
    sf::Texture texture;

    BOOST_CHECK_NO_THROW(
        render::Layer::load_texture(texture, "assets/img/dice/j_face_g.png"));
    BOOST_CHECK_GT(texture.getSize().x, 0u);
    BOOST_CHECK_THROW(
        render::Layer::load_texture(texture, "assets/img/dice/not-found.png"),
        std::runtime_error);
}

BOOST_AUTO_TEST_CASE(Layer_loads_fonts_and_reports_missing_fonts)
{
    sf::Font font;

    BOOST_CHECK_NO_THROW(
        render::Layer::load_font(font, "assets/fonts/PirataOne.ttf"));
    BOOST_CHECK_THROW(
        render::Layer::load_font(font, "assets/fonts/not-found.ttf"),
        std::runtime_error);
}