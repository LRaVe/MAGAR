#include <boost/test/unit_test.hpp>
#include "../../src/shared/GameEngine/RuleEngine.h"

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

class DummyAction : public GameEngine::Action {
    public:
    void execute (state::GameState& state) override {}
    bool validate (GameEngine::RuleEngine& rules,state::GameState& state) override {return true;}
};

BOOST_AUTO_TEST_CASE(RuleEngine_is_valid_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    DummyAction action;
    BOOST_CHECK_NO_THROW(rules.is_valid(state,action));
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_heal_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK(rules.possible_actions(state).empty());

    // if pawn->get_place() ==Place::Hospital and can_heal(pawn,state)==true
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    state.get_current_player().get_warrior().set_place(state::Place::Hospital);
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),1);

    state.set_draw({state::Dice::TRISKELL,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),0);
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_revive_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    
    // if pawn->get_place()==Place::Cimetery and can_revive==true
    state.get_current_player().get_warrior().set_place(state::Place::Cimetery);
    state.set_draw({state::Dice::WARRIOR,state::Dice::WARRIOR,state::Dice::WARRIOR});
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),1);

    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),0);
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_fight_move_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;

    state.get_current_player().get_warrior().set_place(state::Place::Camp);
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),0);

    state.get_current_player().get_warrior().set_place(state::Place::Arena);
    state.get_current_player().get_warrior().set_position(state::Position(1,1));
    state.get_players()[1].get_warrior().set_place(state::Place::Arena);
    state.get_players()[1].get_warrior().set_position(state::Position(3,3));
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    BOOST_CHECK_NO_THROW(rules.possible_actions(state));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),6);

    state.get_players()[1].get_warrior().set_position(state::Position(1,2));
    BOOST_CHECK_EQUAL(rules.possible_actions(state).size(),6);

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

    // case étoilée 2,-4
    state.get_current_player().get_sorcerer().set_place(state::Place::Arena);
    state.get_current_player().get_sorcerer().set_position(state::Position(2,-4));
    BOOST_CHECK(rules.can_cast(state.get_current_player().get_sorcerer(),spell,state));

}

