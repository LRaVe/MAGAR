#include <boost/test/unit_test.hpp>
#include "../../src/shared/GameEngine/RuleEngine.h"
#include "../../src/shared/GameEngine/AttackAction.h"
#include "../../src/shared/GameEngine/CastAction.h"
#include "../../src/shared/GameEngine/HealAction.h"
#include "../../src/shared/GameEngine/MoveAction.h"
#include "../../src/shared/GameEngine/ReviveAction.h"
#include "../../src/shared/GameEngine/Spell.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/GameEngine/GameOverManager.h"

#include <algorithm>
#include <array>
#include <memory>
#include <vector>

template <typename ActionType>
std::size_t count_actions(
    const std::vector<std::shared_ptr<GameEngine::Action>>& actions)
{
    return static_cast<std::size_t>(std::count_if(
        actions.begin(),
        actions.end(),
        [](const std::shared_ptr<GameEngine::Action>& action) {
            return std::dynamic_pointer_cast<ActionType>(action) != nullptr;
        }));
}

BOOST_AUTO_TEST_CASE(TestStaticAssert)
{
    BOOST_CHECK(1);
}

BOOST_AUTO_TEST_CASE(RuleEngine_compilation_test)
{
    GameEngine::RuleEngine rules;
    (void)rules;
    BOOST_CHECK(true);
}


BOOST_AUTO_TEST_CASE(RuleEngine_camp_entries_for_test)
{
    GameEngine::RuleEngine rules;
    const auto check_entries = [&rules](
        state::Color color,
        const std::array<state::Position, 4>& expected) {
        const auto entries = rules.camp_entries_for(color);
        BOOST_REQUIRE(entries.has_value());
        for (std::size_t i = 0; i < expected.size(); ++i) {
            BOOST_CHECK_EQUAL((*entries)[i].q, expected[i].q);
            BOOST_CHECK_EQUAL((*entries)[i].r, expected[i].r);
        }
    };

    check_entries(state::Color::Red, {
        state::Position(0, -5),state::Position(-1, -4),
        state::Position(-3, -2),state::Position(-2, -3)
    });
    check_entries(state::Color::Blue, {
        state::Position(5, -5),state::Position(5, -4),
        state::Position(5, -3),state::Position(5, -2)
    });
    check_entries(state::Color::Green, {
        state::Position(-5, 5),state::Position(-5, 2),
        state::Position(-5, 3),state::Position(-5, 4)
    });
    check_entries(state::Color::Yellow, {
        state::Position(0, 5),state::Position(2, 3),
        state::Position(3, 2),state::Position(1, 4)
    });
    BOOST_CHECK(!rules.camp_entries_for(static_cast<state::Color>(-1)));
}

class DummyAction : public GameEngine::Action {
    public:
    bool valid = true;
    void execute (state::GameState& state) override {(void)state;}
    bool can_apply(state::GameState& state) const override {
        (void)state;
        return valid;
    }
};

BOOST_AUTO_TEST_CASE(RuleEngine_is_valid_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    DummyAction action;
    BOOST_CHECK(rules.is_valid(state,action));
    action.valid = false;
    BOOST_CHECK(!rules.is_valid(state,action));
}

BOOST_AUTO_TEST_CASE(RuleEngine_can_move_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(0, 0));
    state.set_draw({state::Dice::WARRIOR});

    BOOST_CHECK(rules.can_move(warrior, state::Position(1, 0), state));
    BOOST_CHECK(!rules.can_move(warrior, state::Position(2, 0), state));

    state.set_draw({});
    BOOST_CHECK(!rules.can_move(warrior, state::Position(1, 0), state));
    warrior.set_place(state::Place::Camp);
    BOOST_CHECK(!rules.can_move(warrior, state::Position(1, 0), state));
}

BOOST_AUTO_TEST_CASE(RuleEngine_can_attack_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    auto& attacker = state.get_current_player().get_warrior();
    auto& target = state.get_players()[1].get_warrior();

    attacker.set_place(state::Place::Arena);
    target.set_place(state::Place::Arena);
    attacker.set_position(state::Position(0, 0));
    target.set_position(state::Position(1, 0));
    BOOST_CHECK(rules.can_attack(attacker, target, state));

    target.set_place(state::Place::Camp);
    BOOST_CHECK(!rules.can_attack(attacker, target, state));
}

BOOST_AUTO_TEST_CASE(RuleEngine_can_heal_and_revive_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();

    warrior.set_place(state::Place::Hospital);
    state.set_draw({
        state::Dice::WARRIOR,
        state::Dice::TRISKELL,
        state::Dice::TRISKELL
    });
    BOOST_CHECK(rules.can_heal(warrior, state));
    state.set_draw({state::Dice::TRISKELL, state::Dice::TRISKELL,
                    state::Dice::TRISKELL});
    BOOST_CHECK(!rules.can_heal(warrior, state));

    warrior.set_place(state::Place::Cimetery);
    state.set_draw({state::Dice::WARRIOR, state::Dice::WARRIOR,
                    state::Dice::WARRIOR});
    BOOST_CHECK(rules.can_revive(warrior, state));
    state.set_draw({state::Dice::WARRIOR, state::Dice::WARRIOR,
                    state::Dice::TRISKELL});
    BOOST_CHECK(!rules.can_revive(warrior, state));
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_heal_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    state.set_draw({state::Dice::TRISKELL,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),13);

    // if pawn->get_place() ==Place::Hospital and can_heal(pawn,state)==true
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    state.get_current_player().get_warrior().set_place(state::Place::Hospital);
    auto actions = rules.possible_actions(state);
    BOOST_CHECK_EQUAL(actions.size(),14);
    BOOST_CHECK_EQUAL(state.get_current_player().get_sorcerer().get_position().q,-6);
    BOOST_CHECK_EQUAL(state.get_current_player().get_sorcerer().get_position().r,0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::HealAction>(actions),1);
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_revive_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    
    // if pawn->get_place()==Place::Cimetery and can_revive==true
    state.get_current_player().get_warrior().set_place(state::Place::Cimetery);
    state.set_draw({state::Dice::WARRIOR,state::Dice::WARRIOR,state::Dice::WARRIOR});
    auto actions = rules.possible_actions(state);
    BOOST_CHECK_EQUAL(actions.size(),2);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::ReviveAction>(actions),1);

    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),13);
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_fight_move_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;

    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),17);

    state.get_current_player().get_warrior().set_place(state::Place::Arena);
    state.get_current_player().get_warrior().set_position(state::Position(1,1));
    state.get_players()[1].get_warrior().set_place(state::Place::Arena);
    state.get_players()[1].get_warrior().set_position(state::Position(3,3));
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    auto actions = rules.possible_actions(state);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),18);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),0);
    BOOST_CHECK_EQUAL(actions.size(),19);

    state.get_players()[1].get_warrior().set_position(state::Position(1,2));
    actions = rules.possible_actions(state);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),17);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),1);
    BOOST_CHECK_EQUAL(actions.size(),19);
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_cast_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    auto& sorcerer = state.get_current_player().get_sorcerer();
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2,-4));
    state.set_draw({state::Dice::TRISKELL,state::Dice::TRISKELL,state::Dice::TRISKELL});

    auto actions = rules.possible_actions(state);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions),6);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),12);
    BOOST_CHECK_EQUAL(actions.size(),19);

    sorcerer.activated();
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),13);
    sorcerer.reset_can_action();
    sorcerer.set_position(state::Position(1, -1));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),13);

    sorcerer.set_position(state::Position(2, -4));
    state.get_players()[1].get_warrior().set_place(state::Place::Hospital);
    state.get_players()[2].get_sorcerer().set_place(state::Place::Cimetery);
    actions = rules.possible_actions(state);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions), 8);
}

class TestSpell : public GameEngine::Spell {
public :
    mutable int execution_count=0;
    mutable bool executed=false;
    void execute(state::GameState& state) const override {
        (void)state;
        execution_count=execution_count+1;
        executed=true;
    }

    int get_nb_of_dice(state::GameState&) override {
        return 1;
    }
};

BOOST_AUTO_TEST_CASE(RuleEngine_can_cast_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    state.get_current_player().get_sorcerer().set_place(state::Place::Camp);
    state.get_current_player().get_sorcerer().set_position(state::Position(0,0));
    TestSpell spell;
    BOOST_CHECK(!rules.can_cast(state.get_current_player().get_sorcerer(),spell,state));

    state.get_current_player().get_sorcerer().set_place(state::Place::Arena);
    BOOST_CHECK(!rules.can_cast(state.get_current_player().get_sorcerer(),spell,state));
    state.get_current_player().get_sorcerer().set_position(state::Position(2,-4));
    BOOST_CHECK(rules.can_cast(state.get_current_player().get_sorcerer(),spell,state));
}

BOOST_AUTO_TEST_CASE(RuleEngine_camp_position_for_null_test)
{
    GameEngine::RuleEngine rules;
    BOOST_CHECK(!rules.camp_position_for(static_cast<state::Color>(-1)));
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_game_over_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    GameEngine::GameOverManager game_over_manager;
    state.get_stone().set_position(state::Position(-6,0));
    state.get_current_player().get_warrior().set_place(state::Place::Camp);
    state.get_current_player().get_warrior().set_position(state::Position(-6,0));
    BOOST_CHECK(game_over_manager.is_game_over(state));
    BOOST_CHECK_EQUAL(game_over_manager.get_winner(state)->getColor(),state.get_current_player().get_warrior().get_color());
    BOOST_CHECK_EQUAL(rules.possible_actions(state).empty(),true);
}

BOOST_AUTO_TEST_CASE(RuleEngine_go_back_to_camp_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    auto& warrior = state.get_current_player().get_warrior();
    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(0,-5));
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    auto actions=rules.possible_actions(state);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),16);
}