#include <boost/test/unit_test.hpp>
#include "../../src/shared/GameEngine/AttackAction.h"
#include "../../src/shared/state/PlayablePawn.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/AttackDice.h"
#include "../../src/shared/GameEngine/RuleEngine.h"

BOOST_AUTO_TEST_CASE(TestStaticAssert)
{
    BOOST_CHECK(1);
}

BOOST_AUTO_TEST_CASE(AttackAction_compilation_test)
{
    state::PlayablePawn attacker(state::Color::Red,state::Position(0,0));
    state::PlayablePawn target(state::Color::Blue,state::Position(1,0));
    GameEngine::AttackAction attack_action(&attacker,&target);
    (void)attack_action;
    BOOST_CHECK(true);
}

BOOST_AUTO_TEST_CASE(AttackAction_is_enemy_valid_test)
{
    state::PlayablePawn attacker(state::Color::Red,state::Position(0,0));
    state::PlayablePawn target(state::Color::Blue,state::Position(1,0));
    GameEngine::AttackAction attack_action(&attacker,&target);
    BOOST_CHECK(attack_action.is_enemy_valid());


    GameEngine::AttackAction attacker_null(nullptr,&target);
    BOOST_CHECK(!attacker_null.is_enemy_valid());

    GameEngine::AttackAction target_null(&attacker,nullptr);
    BOOST_CHECK(!target_null.is_enemy_valid());

    GameEngine::AttackAction attacker_is_target(&attacker,&attacker);
    BOOST_CHECK(!attacker_is_target.is_enemy_valid());

    state::PlayablePawn target_same_color(state::Color::Red,state::Position(1,3));
    GameEngine::AttackAction target_same_color_action(&attacker,&target_same_color);
    BOOST_CHECK(!target_same_color_action.is_enemy_valid());
}

BOOST_AUTO_TEST_CASE(AttackAction_are_pawns_in_arena_test)
{
    state::PlayablePawn attacker(state::Color::Red,state::Position(0,0));
    state::PlayablePawn target(state::Color::Blue,state::Position(1,0));
    GameEngine::AttackAction attack_action(&attacker,&target);
    BOOST_CHECK(!attack_action.are_pawns_in_arena());

    GameEngine::AttackAction attacker_null(nullptr,&target);
    BOOST_CHECK(!attacker_null.are_pawns_in_arena());

    GameEngine::AttackAction target_null(&attacker,nullptr);
    BOOST_CHECK(!target_null.are_pawns_in_arena());

    attacker.set_place(state::Place::Arena);
    BOOST_CHECK(!attack_action.are_pawns_in_arena());

    target.set_place(state::Place::Arena);
    BOOST_CHECK(attack_action.are_pawns_in_arena());
}

BOOST_AUTO_TEST_CASE(AttackACtion_is_target_adjacent_test)
{
    state::PlayablePawn attacker(state::Color::Red,state::Position(0,0));
    state::PlayablePawn target(state::Color::Blue,state::Position(1,0));
    GameEngine::AttackAction attack_action(&attacker,&target);
    BOOST_CHECK(attack_action.is_target_adjacent());

    GameEngine::AttackAction attack_null(nullptr,&target);
    BOOST_CHECK(!attack_null.is_target_adjacent());

    GameEngine::AttackAction target_null(&attacker,nullptr);
    BOOST_CHECK(!target_null.is_target_adjacent());
}

BOOST_AUTO_TEST_CASE(AttackAction_count_successes_test)
{
    state::PlayablePawn attacker(state::Color::Red,state::Position(0,0));
    state::PlayablePawn target(state::Color::Blue,state::Position(1,0));
    GameEngine::AttackAction attack_action(&attacker,&target);
    std::vector<bool> draw1 = {true, false, true, true};
    std::vector<bool> draw2 = {false, false, false};
    BOOST_CHECK_EQUAL(attack_action.countSuccesses(draw1), 3);
    BOOST_CHECK_EQUAL(attack_action.countSuccesses(draw2), 0);
}

BOOST_AUTO_TEST_CASE(AttackAction_can_apply_test)
{
    state::GameState state;
    state::PlayablePawn attacker=state.get_current_player().get_warrior();
    state::PlayablePawn target=state.get_players()[1].get_warrior();
    GameEngine::AttackAction attack_action(&attacker,&target);
    BOOST_CHECK(!attack_action.can_apply(state));

    attacker.set_place(state::Place::Arena);
    target.set_place(state::Place::Arena);
    BOOST_CHECK(!attack_action.can_apply(state));

    attacker.set_position(state::Position(1,1));
    target.set_position(state::Position(1,0));
    BOOST_CHECK(attack_action.can_apply(state));

    attacker.activated();
    BOOST_CHECK(!attack_action.can_apply(state));
    attacker.reset_can_action();
    BOOST_CHECK(attack_action.can_apply(state));

    GameEngine::AttackAction attacker_null(nullptr,&target);
    BOOST_CHECK(!attacker_null.can_apply(state));
}

BOOST_AUTO_TEST_CASE(Attackaction_execute_test)
{
    state::GameState state;
    state::PlayablePawn attacker=state.get_current_player().get_warrior();
    state::PlayablePawn target=state.get_players()[1].get_warrior();
    GameEngine::AttackAction attack_action(&attacker,&target);
    BOOST_CHECK_NO_THROW(attack_action.execute(state));

    attacker.set_place(state::Place::Arena);
    target.set_place(state::Place::Arena);
    attacker.set_position(state::Position(1,1));
    target.set_position(state::Position(1,0));
    BOOST_CHECK_NO_THROW(attack_action.execute(state));
}

BOOST_AUTO_TEST_CASE(AttackAction_resolve_combat_test)
{
    state::GameState state;
    state::PlayablePawn attacker=state.get_current_player().get_warrior();
    state::PlayablePawn target=state.get_players()[1].get_warrior();
    GameEngine::AttackAction attack_action(&attacker,&target);
    int attacker_successes=3;
    int target_successes=1;
    BOOST_CHECK_NO_THROW(attack_action.resolve_combat(attacker_successes,target_successes));

    int attacker_successes2=0;
    BOOST_CHECK_NO_THROW(attack_action.resolve_combat(attacker_successes2,target_successes));

    int target_successes2=0;
    BOOST_CHECK_NO_THROW(attack_action.resolve_combat(attacker_successes2,target_successes2));

}

BOOST_AUTO_TEST_CASE(AttackAction_get_target_test)
{
    state::PlayablePawn attacker(state::Color::Red,state::Position(0,0));
    state::PlayablePawn target(state::Color::Blue,state::Position(1,0));
    GameEngine::AttackAction attack_action(&attacker,&target);
    BOOST_CHECK_EQUAL(attack_action.get_target(),&target);
}

BOOST_AUTO_TEST_CASE(AttackAction_get_attacker_test)
{
    state::PlayablePawn attacker(state::Color::Red,state::Position(0,0));
    state::PlayablePawn target(state::Color::Blue,state::Position(1,0));
    GameEngine::AttackAction attack_action(&attacker,&target);
    BOOST_CHECK_EQUAL(attack_action.get_attacker(),&attacker);
}

