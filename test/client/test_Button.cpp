#include <boost/test/unit_test.hpp>

#include "../../src/client/render/Button.h"

BOOST_AUTO_TEST_CASE(Button_test)
{
    render::Button button(sf::FloatRect(0, 0, 100, 50), "Test Button");
    BOOST_CHECK_NO_THROW(button.bounds);
}

BOOST_AUTO_TEST_CASE(Button_default_constructor_test)
{
    render::Button button;
    BOOST_CHECK_NO_THROW(button.bounds);
}