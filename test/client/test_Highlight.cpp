#include <boost/test/unit_test.hpp>

#include "../../src/client/render/Highlight.h"
#include "../../src/client/render/HighlightStyle.h"

BOOST_AUTO_TEST_CASE(Highlight_draws_cells_and_pawns_for_every_style)
{
    sf::RenderWindow window(
        sf::VideoMode(800, 600),
        "Highlight test",
        sf::Style::None);
    window.setVisible(false);

    const render::HighlightStyle styles[] = {
        render::MoveHighlight,
        render::AttackHighlight,
        render::HealHighlight,
        render::ReviveHighlight,
        render::TelekinesisHighlight,
        static_cast<render::HighlightStyle>(-1)
    };

    window.clear();
    for (const auto style : styles) {
        render::Highlight cell({100.f, 100.f}, true, style);
        render::Highlight pawn({200.f, 200.f}, false, style);
        cell.draw(window);
        pawn.draw(window);
    }
    window.display();
}