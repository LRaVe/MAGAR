#include <boost/test/unit_test.hpp>
#include <algorithm>
#include "../../src/shared/GameEngine/RuleEngine.h"
#include "../../src/shared/GameEngine/CastAction.h"
#include "../../src/shared/GameEngine/Spell.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/state/Sorcerer.h"
#include "../../src/shared/state/Place.h"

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
    bool can_apply(state::GameState& state) const override { (void)state; return true; }
};

class DummySpell : public GameEngine::Spell {
public:
    void execute(state::GameState& state) const override { (void)state; }
    int get_nb_of_dice(state::GameState& state) override { (void)state; return 1; }
};

BOOST_AUTO_TEST_CASE(RuleEngine_is_valid_test)
{
    GameEngine::RuleEngine rules;
    state::GameState state;
    DummyAction action;
    BOOST_CHECK_NO_THROW(rules.is_valid(state,action));
}

BOOST_AUTO_TEST_CASE(RuleEngine_possible_actions_test)
{
    GameEngine::RuleEngine rules;
    state::GameState game_state;
    state::Sorcerer& sorcerer =
        game_state.get_current_player().get_sorcerer();
    sorcerer.set_position(state::Position(2, -4));
    sorcerer.set_place(state::Place::Arena);

    const auto count_cast_actions = [](const auto& actions) {
        return std::count_if(
            actions.begin(),
            actions.end(),
            [](const std::shared_ptr<GameEngine::Action>& action) {
                return dynamic_cast<GameEngine::CastAction*>(action.get()) != nullptr;
            });
    };

    BOOST_CHECK(count_cast_actions(rules.possible_actions(game_state)) > 0);

    sorcerer.can_spell = false;
    BOOST_CHECK_EQUAL(count_cast_actions(rules.possible_actions(game_state)), 0);

    sorcerer.can_spell = true;
    sorcerer.set_position(state::Position(1, -1));
    BOOST_CHECK_EQUAL(count_cast_actions(rules.possible_actions(game_state)), 0);
}

BOOST_AUTO_TEST_CASE(RuleEngine_can_move_test)
{}

BOOST_AUTO_TEST_CASE(RuleEngine_can_attack_test)
{}

BOOST_AUTO_TEST_CASE(RuleEngine_can_cast_test)
{
    GameEngine::RuleEngine rules;
    state::GameState game_state;
    state::Sorcerer& sorcerer =
        game_state.get_current_player().get_sorcerer();
    DummySpell spell;

    sorcerer.set_position(state::Position(2, -4));
    sorcerer.set_place(state::Place::Arena);
    BOOST_CHECK(rules.can_cast(sorcerer, spell, game_state));

    sorcerer.can_spell = false;
    BOOST_CHECK(!rules.can_cast(sorcerer, spell, game_state));

    sorcerer.can_spell = true;
    sorcerer.set_place(state::Place::Camp);
    BOOST_CHECK(!rules.can_cast(sorcerer, spell, game_state));

    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(1, -1));
    BOOST_CHECK(!rules.can_cast(sorcerer, spell, game_state));
}

