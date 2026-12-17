#include <boost/test/unit_test.hpp>

#include <memory>

#include "../../src/client/client/ClientInput.h"
#include "../../src/client/render/Transformator.h"
#include "../../src/client/render/UIState.h"
#include "../../src/client/render/constant.hpp"
#include "../../src/shared/GameEngine/AttackAction.h"
#include "../../src/shared/GameEngine/Engine.h"
#include "../../src/shared/GameEngine/MoveAction.h"
#include "../../src/shared/state/Board.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/Player.h"

namespace {

class ClientInputFixture {
public:
    sf::RenderWindow window{
        sf::VideoMode(1400, 800),
        "ClientInput test",
        sf::Style::None
    };
    GameEngine::Engine engine;
    render::UIState ui_state;
    client::ClientInput input;

    ClientInputFixture()
        : input(window, engine, ui_state)
    {
        window.setVisible(false);
        sf::View view(sf::FloatRect({0.f, 0.f}, {1400.f, 800.f}));
        view.setCenter({100.f, 0.f});
        window.setView(view);
        refresh();
    }

    void refresh()
    {
        input.refresh();
        input.handle_event(sf::Event{});
    }

    void click(sf::Vector2f position, sf::Mouse::Button button = sf::Mouse::Left)
    {
        const sf::Vector2i pixel = window.mapCoordsToPixel(position);
        sf::Event event{};
        event.type = sf::Event::MouseButtonPressed;
        event.mouseButton.button = button;
        event.mouseButton.x = pixel.x;
        event.mouseButton.y = pixel.y;
        input.handle_event(event);
    }

    void click_button(const sf::FloatRect& bounds)
    {
        click({bounds.left + bounds.width / 2.f,
               bounds.top + bounds.height / 2.f});
    }

    void click_action(std::size_t index)
    {
        click_button(ui_state.action_buttons.at(index).bounds);
    }

    void click_actor(std::size_t index)
    {
        click_button(ui_state.actor_buttons.at(index).bounds);
    }

    void press_escape()
    {
        sf::Event event{};
        event.type = sf::Event::KeyPressed;
        event.key.code = sf::Keyboard::Escape;
        input.handle_event(event);
    }
};

}

BOOST_AUTO_TEST_CASE(ClientInput_handles_selection_movement_and_end_turn)
{
    ClientInputFixture fixture;
    auto& game_state = fixture.engine.get_state();
    auto& warrior = game_state.get_current_player().get_warrior();
    game_state.set_draw({state::Dice::WARRIOR});
    fixture.refresh();

    fixture.click({0.f, 0.f});
    fixture.click({10.f, 10.f}, sf::Mouse::Right);
    fixture.click_action(2);
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Aucune action de ce type n'est disponible.");

    fixture.click_actor(0);
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Choisissez d'abord un type d'action.");

    fixture.press_escape();
    BOOST_CHECK(!fixture.ui_state.selected_type);
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Choisissez un type d'action.");

    fixture.click_action(0);
    fixture.click_actor(1);
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Ce pion ne peut pas faire cette action.");

    fixture.click_actor(2);
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Ce pion ne peut pas faire cette action.");

    fixture.click_action(0);
    fixture.click_actor(0);
    BOOST_CHECK(fixture.ui_state.selected_type == render::ActionType::Move);
    BOOST_CHECK(fixture.ui_state.selected_pawn == &warrior);
    BOOST_REQUIRE(!fixture.ui_state.highlights.empty());

    fixture.click({0.f, 500.f});
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Cliquez sur une case ou une cible surlignee.");

    const state::Position entry =
        state::Board::camp_info_for(state::Color::Red).entries.front();
    fixture.click(render::Transformator::cell_to_pixel(entry));
    BOOST_CHECK(warrior.get_place() == state::Place::Arena);
    BOOST_CHECK(warrior.get_position() == entry);

    fixture.click_button(fixture.ui_state.end_turn_button.bounds);
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Nouveau tour. Choisissez un type d'action.");
}

BOOST_AUTO_TEST_CASE(ClientInput_selects_and_submits_attacks)
{
    ClientInputFixture fixture;
    auto& game_state = fixture.engine.get_state();
    auto& attacker = game_state.get_current_player().get_warrior();
    auto& target = game_state.get_players()[1].get_warrior();
    attacker.set_place(state::Place::Arena);
    attacker.set_position(state::Position(0, 0));
    target.set_place(state::Place::Arena);
    target.set_position(state::Position(1, 0));
    game_state.get_stone().set_position(state::Position(5, 0));
    game_state.set_draw({state::Dice::WARRIOR});
    fixture.refresh();

    fixture.click_action(2);
    fixture.click_actor(0);
    BOOST_REQUIRE(!fixture.ui_state.highlights.empty());
    game_state.get_dragon().set_position(target.get_position());
    fixture.click(render::Transformator::pawn_to_pixel(target));
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Cliquez sur une case ou une cible surlignee.");
    game_state.get_dragon().set_position(state::Position(5, 0));
    fixture.click(render::Transformator::pawn_to_pixel(target));
    BOOST_CHECK_EQUAL(
        fixture.ui_state.message,
        "Action effectuee. Choisissez un type d'action.");
}

BOOST_AUTO_TEST_CASE(ClientInput_selects_move_with_stone)
{
    ClientInputFixture fixture;
    auto& game_state = fixture.engine.get_state();
    auto& warrior = game_state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(1, 0));
    game_state.get_stone().set_position(state::Position(1, 0));
    game_state.set_draw({state::Dice::WARRIOR});
    fixture.refresh();

    fixture.click_action(1);
    fixture.click_actor(0);
    BOOST_CHECK(
        fixture.ui_state.selected_type == render::ActionType::MoveWithStone);
    BOOST_REQUIRE(!fixture.ui_state.highlights.empty());

    const sf::Vector2f destination = fixture.ui_state.highlights.front().center;
    fixture.click(destination);
    BOOST_CHECK(warrior.get_place() == state::Place::Arena);
    BOOST_CHECK(
        game_state.get_stone().get_position() == warrior.get_position());
}

BOOST_AUTO_TEST_CASE(ClientInput_submits_heal_and_revive_actions)
{
    {
        ClientInputFixture fixture;
        auto& game_state = fixture.engine.get_state();
        auto& target = game_state.get_current_player().get_warrior();
        target.set_place(state::Place::Hospital);
        game_state.set_draw({
            state::Dice::WARRIOR,
            state::Dice::WARRIOR,
            state::Dice::WARRIOR
        });
        fixture.refresh();

        fixture.click_action(3);
        fixture.click_actor(0);
        BOOST_REQUIRE(!fixture.ui_state.highlights.empty());
        fixture.click(render::Transformator::pawn_to_pixel(target));
        BOOST_CHECK(target.get_place() == state::Place::Camp);
    }

    {
        ClientInputFixture fixture;
        auto& game_state = fixture.engine.get_state();
        auto& target = game_state.get_current_player().get_warrior();
        target.set_place(state::Place::Cimetery);
        game_state.set_draw({
            state::Dice::WARRIOR,
            state::Dice::WARRIOR,
            state::Dice::WARRIOR
        });
        fixture.refresh();

        fixture.click_action(4);
        fixture.click_actor(0);
        BOOST_REQUIRE(!fixture.ui_state.highlights.empty());
        fixture.click(render::Transformator::pawn_to_pixel(target));
        BOOST_CHECK(target.get_place() == state::Place::Camp);
    }
}

BOOST_AUTO_TEST_CASE(ClientInput_submits_spell_target_actions)
{
    {
        ClientInputFixture fixture;
        auto& game_state = fixture.engine.get_state();
        auto& caster = game_state.get_current_player().get_sorcerer();
        auto& target = game_state.get_players()[1].get_warrior();
        caster.set_place(state::Place::Arena);
        caster.set_position(state::Position(2, -4));
        caster.reset_can_action();
        target.set_place(state::Place::Hospital);
        game_state.set_draw({state::Dice::SORCERER});
        fixture.refresh();

        fixture.click_action(6);
        BOOST_CHECK(fixture.ui_state.selected_pawn == &caster);
        BOOST_REQUIRE(!fixture.ui_state.highlights.empty());
        fixture.click(render::Transformator::pawn_to_pixel(target));
        BOOST_CHECK_EQUAL(
            fixture.ui_state.message,
            "Action effectuee. Choisissez un type d'action.");
    }

    {
        ClientInputFixture fixture;
        auto& game_state = fixture.engine.get_state();
        auto& caster = game_state.get_current_player().get_sorcerer();
        auto& target = game_state.get_players()[1].get_sorcerer();
        caster.set_place(state::Place::Arena);
        caster.set_position(state::Position(2, -4));
        caster.reset_can_action();
        target.set_place(state::Place::Cimetery);
        game_state.set_draw({state::Dice::SORCERER});
        fixture.refresh();

        fixture.click_action(7);
        BOOST_CHECK(fixture.ui_state.selected_pawn == &caster);
        BOOST_REQUIRE(!fixture.ui_state.highlights.empty());
        fixture.click(render::Transformator::pawn_to_pixel(target));
        BOOST_CHECK_EQUAL(
            fixture.ui_state.message,
            "Action effectuee. Choisissez un type d'action.");
    }

    {
        ClientInputFixture fixture;
        auto& game_state = fixture.engine.get_state();
        auto& caster = game_state.get_current_player().get_sorcerer();
        caster.set_place(state::Place::Arena);
        caster.set_position(state::Position(2, -4));
        caster.reset_can_action();
        game_state.get_stone().set_position(state::Position(0, 0));
        game_state.set_draw({state::Dice::SORCERER});
        fixture.refresh();

        fixture.click_action(5);
        BOOST_CHECK(fixture.ui_state.selected_pawn == &caster);
        BOOST_REQUIRE(!fixture.ui_state.highlights.empty());
        const state::Position destination =
            state::Position(1, 0);
        fixture.click(render::Transformator::cell_to_pixel(destination));
        BOOST_CHECK_EQUAL(
            fixture.ui_state.message,
            "Action effectuee. Choisissez un type d'action.");
    }
}

BOOST_AUTO_TEST_CASE(ClientInput_reports_stale_actions_and_game_over_end_turn)
{
    {
        ClientInputFixture fixture;
        auto& game_state = fixture.engine.get_state();
        auto& warrior = game_state.get_current_player().get_warrior();
        game_state.set_draw({state::Dice::WARRIOR});
        fixture.input.possible_actions = {
            std::make_shared<GameEngine::MoveAction>(
                &warrior, state::Position(3, 0))
        };
        fixture.ui_state.selected_type = render::ActionType::Move;
        fixture.ui_state.selected_pawn = &warrior;

        fixture.click(render::Transformator::cell_to_pixel(
            state::Position(3, 0)));
        BOOST_CHECK_EQUAL(
            fixture.ui_state.message,
            "Cette action n'est plus valide.");
    }

    {
        ClientInputFixture fixture;
        auto& warrior = fixture.engine.get_state()
            .get_current_player().get_warrior();
        fixture.input.possible_actions.clear();
        fixture.ui_state.selected_type = render::ActionType::Move;
        fixture.ui_state.selected_pawn = &warrior;
        fixture.input.handle_event(sf::Event{});
        BOOST_CHECK(fixture.ui_state.highlights.empty());
    }

    {
        ClientInputFixture fixture;
        auto& game_state = fixture.engine.get_state();
        game_state.get_stone().set_position(
            state::Board::camp_info_for(state::Color::Red).cell);
        const int initial_turn = game_state.get_turn();
        fixture.click_button(fixture.ui_state.end_turn_button.bounds);
        BOOST_CHECK_EQUAL(
            fixture.ui_state.message,
            "Impossible de terminer le tour.");
        BOOST_CHECK_EQUAL(game_state.get_turn(), initial_turn);
    }
}
