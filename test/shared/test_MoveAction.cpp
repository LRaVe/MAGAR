#include <boost/test/unit_test.hpp>
#include "../../src/shared/GameEngine/MoveAction.h"
#include "../../src/shared/state/PlayablePawn.h"
#include "../../src/shared/state/Warrior.h"
#include "../../src/shared/state/Sorcerer.h"
#include "../../src/shared/state/Dragon.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/ClassicTile.h"
#include "../../src/shared/GameEngine/RuleEngine.h"

#include <memory>

BOOST_AUTO_TEST_CASE(MoveAction_compilation_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(0,0));
    state::Position destination(1,0);
    GameEngine::MoveAction action(&pawn,destination);
    (void)action;
    BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(MoveAction_can_apply_null_target_test)
{
    state::Position destination(1,0);
    GameEngine::MoveAction action(nullptr,destination);
    state::GameState state;
    BOOST_CHECK(!action.can_apply(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_can_apply_invalid_destination_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(0,0));
    state::Position destination(10,10);
    GameEngine::MoveAction action(&pawn,destination);
    state::GameState state;
    pawn.set_place(state::Place::Arena);
    BOOST_CHECK(!action.can_apply(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_can_apply_valid_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(0,0));
    state::Position destination(1,0);
    GameEngine::MoveAction action(&pawn,destination);
    state::GameState state;
    pawn.set_place(state::Place::Arena);
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK(action.can_apply(state));

}

BOOST_AUTO_TEST_CASE(MoveAction_can_apply_requires_carrying_stone_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(0, 0));
    state.get_stone().set_position(state::Position(1, 0));
    state.set_draw({state::Dice::WARRIOR});
    GameEngine::MoveAction action(&warrior, state::Position(1, 0), true);

    BOOST_CHECK(!action.can_apply(state));

    state.get_stone().set_position(warrior.get_position());
    BOOST_CHECK(action.can_apply(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_can_apply_requires_class_die_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    state.set_draw({state::Dice::TRISKELL});

    GameEngine::MoveAction action(&warrior, state::Position(1, 0));
    BOOST_CHECK(!action.can_apply(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_is_pawn_eligible_test)
{
    state::GameState state;
    state::Warrior warrior(state::Color::Red, state::Position(0, 0));
    state::Dragon dragon(state::Position(0, 0));
    GameEngine::MoveAction null_action(nullptr, state::Position(1, 0));
    GameEngine::MoveAction warrior_action(&warrior, state::Position(1, 0));
    GameEngine::MoveAction dragon_action(&dragon, state::Position(1, 0));

    BOOST_CHECK(!null_action.is_pawn_eligible());
    BOOST_CHECK(warrior_action.is_pawn_eligible());

    warrior.set_place(state::Place::Arena);
    BOOST_CHECK(warrior_action.is_pawn_eligible());
    warrior.set_place(state::Place::Hospital);
    BOOST_CHECK(!warrior_action.is_pawn_eligible());
    BOOST_CHECK(dragon_action.is_pawn_eligible());
}

BOOST_AUTO_TEST_CASE(MoveAction_camp_entry_destination_test)
{
    state::GameState state;
    state::Warrior warrior(state::Color::Red, state::Position(0, 0));
    const state::Position entry(0, -5);
    GameEngine::MoveAction action(&warrior, entry);

    warrior.set_place(state::Place::Camp);
    BOOST_CHECK(action.is_destination_valid(state));

    GameEngine::MoveAction non_entry(&warrior, state::Position(-4, 0));
    BOOST_CHECK(!non_entry.is_destination_valid(state));

    state.get_board().set_tile_at(entry, nullptr);
    BOOST_CHECK(!action.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_return_to_camp_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    const state::Position entry(0, -5);
    const state::Position camp(-6, 0);
    warrior.set_place(state::Place::Arena);

    GameEngine::MoveAction return_action(&warrior, camp);
    warrior.set_position(state::Position(0, 0));
    BOOST_CHECK(!return_action.is_destination_valid(state));

    warrior.set_position(entry);
    state.set_draw({state::Dice::WARRIOR, state::Dice::TRISKELL});
    BOOST_REQUIRE(return_action.can_apply(state));
    return_action.execute(state);

    BOOST_CHECK(warrior.get_place() == state::Place::Camp);
    BOOST_CHECK(warrior.get_position().q == camp.q);
    BOOST_CHECK(warrior.get_position().r == camp.r);
    BOOST_CHECK_EQUAL(state.get_draw_dice().get_draw().size(), 1);
}

BOOST_AUTO_TEST_CASE(MoveAction_camp_entry_occupied_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    auto& sorcerer = state.get_current_player().get_sorcerer();
    const state::Position entry(0, -5);
    GameEngine::MoveAction action(&warrior, entry);

    warrior.set_place(state::Place::Camp);
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(entry);
    BOOST_CHECK(!action.is_destination_valid(state));

    sorcerer.set_place(state::Place::Camp);
    state.get_dragon().set_position(state::Position(0, -4));
    BOOST_CHECK(action.is_destination_valid(state));

    state.get_dragon().set_position(entry);
    BOOST_CHECK(!action.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_camp_entry_ignores_moving_pawn_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    const state::Position entry(0, -5);
    warrior.set_place(state::Place::Camp);
    warrior.set_position(entry);

    GameEngine::MoveAction action(&warrior, entry);
    BOOST_CHECK(action.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_camp_entry_invalid_color_test)
{
    state::GameState state;
    state::Warrior warrior(static_cast<state::Color>(-1), state::Position(0, 0));
    warrior.set_place(state::Place::Camp);
    GameEngine::MoveAction action(&warrior, state::Position(-5, 0));

    BOOST_CHECK_THROW(action.is_destination_valid(state),std::invalid_argument);
}

BOOST_AUTO_TEST_CASE(MoveAction_arena_destination_invalid_cases_test)
{
    state::GameState state;
    state::Warrior warrior(state::Color::Red, state::Position(0, 0));
    warrior.set_place(state::Place::Arena);

    GameEngine::MoveAction non_adjacent(&warrior, state::Position(2, 0));
    BOOST_CHECK(!non_adjacent.is_destination_valid(state));

    warrior.set_position(state::Position(5, 0));
    GameEngine::MoveAction outside_radius(&warrior, state::Position(5, 1));
    BOOST_CHECK(!outside_radius.is_destination_valid(state));

    warrior.set_position(state::Position(0, 0));
    state.get_board().set_tile_at(state::Position(1, 0), nullptr);
    GameEngine::MoveAction missing_tile(&warrior, state::Position(1, 0));
    BOOST_CHECK(!missing_tile.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_destination_null_and_ineligible_test)
{
    state::GameState state;
    GameEngine::MoveAction null_action(nullptr, state::Position(1, 0));
    BOOST_CHECK(!null_action.is_destination_valid(state));

    state::Warrior warrior(state::Color::Red, state::Position(0, 0));
    warrior.set_place(state::Place::Hospital);
    GameEngine::MoveAction hospital_action(&warrior, state::Position(1, 0));
    BOOST_CHECK(!hospital_action.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_arena_occupied_destination_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    auto& target = state.get_players()[1].get_warrior();
    const state::Position destination(1, 0);
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(0, 0));
    target.set_place(state::Place::Arena);
    target.set_position(destination);

    GameEngine::MoveAction action(&warrior, destination);
    target.set_position(state::Position(2, 0));
    BOOST_CHECK(action.is_destination_valid(state));

    target.set_position(destination);
    BOOST_CHECK(!action.is_destination_valid(state));

    target.set_position(state::Position(destination.q, destination.r + 1));
    BOOST_CHECK(action.is_destination_valid(state));

    target.set_place(state::Place::Camp);
    BOOST_CHECK(action.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_dragon_destination_test)
{
    state::GameState state;
    auto& dragon = state.get_dragon();
    dragon.set_position(state::Position(1, -3));

    GameEngine::MoveAction onto_star(&dragon, state::Position(2, -4));
    BOOST_CHECK(!onto_star.is_destination_valid(state));

    dragon.set_position(state::Position(0, 0));
    GameEngine::MoveAction onto_regular_tile(&dragon, state::Position(1, 0));
    BOOST_CHECK(onto_regular_tile.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_playable_pawn_can_enter_star_tile_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    const state::Position destination(2, -4);
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(1, -4));

    GameEngine::MoveAction action(&warrior, destination);
    BOOST_CHECK(action.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_has_required_die_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(0,0));
    state::Position destination(1,0);
    GameEngine::MoveAction action(&pawn,destination);
    state::GameState state;
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK(action.has_required_die(state));
    state.set_draw({state::Dice::WARRIOR});
    BOOST_CHECK(!action.has_required_die(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_has_required_die_by_pawn_type_test)
{
    state::GameState state;
    state::Warrior warrior(state::Color::Red, state::Position(0, 0));
    state::Sorcerer sorcerer(state::Color::Red, state::Position(0, 0));
    state::PlayablePawn generic_pawn(state::Color::Red, state::Position(0, 0));
    state::Dragon dragon(state::Position(0, 0));

    GameEngine::MoveAction warrior_action(&warrior, state::Position(1, 0));
    GameEngine::MoveAction sorcerer_action(&sorcerer, state::Position(1, 0));
    GameEngine::MoveAction generic_action(&generic_pawn, state::Position(1, 0));
    GameEngine::MoveAction dragon_action(&dragon, state::Position(1, 0));

    state.set_draw({state::Dice::WARRIOR});
    BOOST_CHECK(warrior_action.has_required_die(state));
    BOOST_CHECK(!sorcerer_action.has_required_die(state));

    state.set_draw({state::Dice::SORCERER});
    BOOST_CHECK(sorcerer_action.has_required_die(state));
    BOOST_CHECK(!generic_action.has_required_die(state));

    state.set_draw({state::Dice::TRISKELL});
    BOOST_CHECK(generic_action.has_required_die(state));
    BOOST_CHECK(dragon_action.has_required_die(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(0,0));
    state::Position destination(1,0);
    GameEngine::MoveAction action(&pawn,destination);
    state::GameState state;
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    pawn.set_place(state::Place::Arena);
    BOOST_CHECK(action.can_apply(state));
    action.execute(state);
    BOOST_CHECK(pawn.get_position().q==1 && pawn.get_position().r==0);
    BOOST_CHECK_EQUAL(state.get_draw_dice().get_draw().size(), 2);

    GameEngine::MoveAction action2(nullptr,destination);
    action2.execute(state);
    BOOST_CHECK_EQUAL(pawn.get_position().q, 1);
    BOOST_CHECK_EQUAL(pawn.get_position().r, 0);
}
/*
BOOST_AUTO_TEST_CASE(MoveAction_can_choose_whether_to_move_stone_test)
{
    state::GameState state;
    auto& pawn = state.get_current_player().get_warrior();
    pawn.set_place(state::Place::Arena);
    state.set_draw({state::Dice::WARRIOR, state::Dice::TRISKELL});

    GameEngine::MoveAction move_without_stone(&pawn, state::Position(1, 0));
    BOOST_REQUIRE(move_without_stone.can_apply(state));
    move_without_stone.execute(state);
    BOOST_CHECK_EQUAL(state.get_stone().get_position().q, 0);
    BOOST_CHECK_EQUAL(state.get_stone().get_position().r, 0);

    pawn.set_position(state::Position(0, 0));
    state.get_stone().set_position(pawn.get_position());
    state.set_draw({state::Dice::WARRIOR, state::Dice::TRISKELL});

    GameEngine::MoveAction move_with_stone(&pawn, state::Position(1, 0), true);
    BOOST_REQUIRE(move_with_stone.can_apply(state));
    move_with_stone.execute(state);
    BOOST_CHECK_EQUAL(state.get_stone().get_position().q, 1);
    BOOST_CHECK_EQUAL(state.get_stone().get_position().r, 0);
}*/

BOOST_AUTO_TEST_CASE(MoveAction_execute_invalid_move_test)
{
    state::Warrior warrior(state::Color::Red, state::Position(0, 0));
    warrior.set_place(state::Place::Arena);
    state::GameState state;
    state.set_draw({state::Dice::TRISKELL});
    GameEngine::MoveAction action(&warrior, state::Position(1, 0));

    action.execute(state);

    BOOST_CHECK_EQUAL(warrior.get_position().q, 0);
    BOOST_CHECK_EQUAL(warrior.get_position().r, 0);
    BOOST_CHECK_EQUAL(state.get_draw_dice().get_draw().size(), 1);
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_camp_entry_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    const state::Position entry(0, -5);
    warrior.set_place(state::Place::Camp);
    state.set_draw({state::Dice::WARRIOR, state::Dice::TRISKELL});
    GameEngine::MoveAction action(&warrior, entry);

    BOOST_REQUIRE(action.can_apply(state));
    action.execute(state);

    BOOST_CHECK_EQUAL(warrior.get_position().q, entry.q);
    BOOST_CHECK_EQUAL(warrior.get_position().r, entry.r);
    BOOST_CHECK_EQUAL(state.get_draw_dice().get_draw().size(), 1);
}

BOOST_AUTO_TEST_CASE(MoveAction_get_pawn_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(0,0));
    state::Position destination(1,0);
    GameEngine::MoveAction action(&pawn,destination);
    BOOST_CHECK_EQUAL(action.get_pawn(),&pawn);
}


BOOST_AUTO_TEST_CASE(MoveAction_playable_place_not_camp_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(3,3));
    pawn.set_place(state::Place::Arena);
    state::Position destination(3,4);
    GameEngine::MoveAction action(&pawn,destination);
    state::GameState state;
    BOOST_CHECK(!action.is_destination_valid(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_pawn_not_playable_test)
{
    state::Dragon dragon(state::Position(0,0));
    state::Position destination(1,0);
    GameEngine::MoveAction action(&dragon,destination);
    state::GameState state;
    BOOST_CHECK_NO_THROW(action.execute(state));
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_carrying_stone_test)
{
    state::GameState state;
    auto& warrior=state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(1,0));
    state.get_stone().set_position(warrior.get_position());
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    GameEngine::MoveAction action(&warrior,state::Position(2,0),true);
    BOOST_REQUIRE(action.can_apply(state));
    action.execute(state);

    BOOST_CHECK(warrior.get_position()==state::Position(2,0));
    BOOST_CHECK(state.get_stone().get_position()==state::Position(2,0));
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_does_not_move_stone_by_default_test)
{
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    const state::Position origin(1,0);
    const state::Position destination(2,0);
    warrior.set_place(state::Place::Arena);
    warrior.set_position(origin);
    state.get_stone().set_position(origin);
    state.set_draw({state::Dice::WARRIOR});

    GameEngine::MoveAction action(&warrior,destination);
    BOOST_REQUIRE(action.can_apply(state));
    action.execute(state);

    BOOST_CHECK(warrior.get_position()==destination);
    BOOST_CHECK(state.get_stone().get_position()==origin);
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_dragon_move_test)
{
    state::GameState state;
    auto& dragon = state.get_dragon();
    auto& target = state.get_players()[1].get_warrior();
    auto& nearby_pawn = state.get_players()[2].get_sorcerer();
    const state::Position destination(1,0);
    dragon.set_position(state::Position(0,0));
    target.set_place(state::Place::Arena);
    target.set_position(destination);
    nearby_pawn.set_place(state::Place::Arena);
    nearby_pawn.set_position(state::Position(2,0));
    state.set_draw({state::Dice::TRISKELL});

    GameEngine::MoveAction action(&dragon,destination);
    BOOST_REQUIRE(action.can_apply(state));
    action.execute(state);

    BOOST_CHECK(dragon.get_position()==destination);
    BOOST_CHECK(target.get_place()==state::Place::Cimetery);
    BOOST_CHECK(nearby_pawn.get_place()==state::Place::Arena);
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_dragon_move_to_empty_tile_test)
{
    state::GameState state;
    auto& dragon = state.get_dragon();
    const state::Position destination(3,0);
    dragon.set_position(state::Position(2,0));
    state.set_draw({state::Dice::TRISKELL});

    GameEngine::MoveAction action(&dragon,destination);
    BOOST_REQUIRE(action.can_apply(state));
    action.execute(state);

    BOOST_CHECK(dragon.get_position()==destination);
}

BOOST_AUTO_TEST_CASE(MoveAction_execute_dragon_move_to_hospital_test)
{
    state::GameState state;
    auto& dragon = state.get_dragon();
    auto& target = state.get_players()[1].get_sorcerer();
    const state::Position destination(3,0);
    dragon.set_position(state::Position(2,0));
    target.set_place(state::Place::Arena);
    target.set_position(destination);
    state.set_draw({state::Dice::TRISKELL});

    GameEngine::MoveAction action(&dragon,destination);
    BOOST_REQUIRE(action.can_apply(state));
    action.execute(state);

    BOOST_CHECK(dragon.get_position()==destination);
    BOOST_CHECK(target.get_place()==state::Place::Hospital);
}

BOOST_AUTO_TEST_CASE(MoveAction_get_destination_test)
{
    state::PlayablePawn pawn(state::Color::Red, state::Position(0,0));
    const state::Position destination(1,0);
    GameEngine::MoveAction action(&pawn,destination);

    BOOST_CHECK(action.get_destination()==destination);
}

BOOST_AUTO_TEST_CASE(MoveAction_moves_stone_test)
{
    state::PlayablePawn pawn(state::Color::Red,state::Position(0,0));
    state::Position destination(1,0);
    GameEngine::MoveAction action(&pawn,destination,true);
    BOOST_CHECK(action.moves_stone());
}