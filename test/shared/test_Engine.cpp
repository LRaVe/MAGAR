#include <boost/test/unit_test.hpp>
#include "../../src/shared/GameEngine/Engine.h"
#include "../../src/shared/GameEngine/AttackAction.h"
#include "../../src/shared/GameEngine/CastAction.h"
#include "../../src/shared/GameEngine/HealAction.h"
#include "../../src/shared/GameEngine/ReviveAction.h"
#include "../../src/shared/GameEngine/MoveAction.h"
#include "../../src/shared/state/GameState.h"
#include "../../src/shared/GameEngine/EndTurnAction.h"

#include <algorithm>

namespace {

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

}

BOOST_AUTO_TEST_CASE(TestStaticAssert)
{
    BOOST_CHECK(1);
}

BOOST_AUTO_TEST_CASE(GameEngine_compilation_test)
{
    state::GameState state;
    (void)state;
    GameEngine::Engine engine;
    (void)engine;
    BOOST_CHECK(true); 
}

class DummyAction : public GameEngine::Action {
    public:
    void execute(state::GameState& state) override {}
    bool can_apply(state::GameState& state) const override {return true;}
};

class InvalidAction : public GameEngine::Action {
    public:
    void execute(state::GameState& state) override {}
    bool can_apply(state::GameState& state) const override {return false;}
};

class WinningAction : public GameEngine::Action {
public:
    void execute(state::GameState& state) override
    {
        state.get_stone().set_position(state::Position(6, 0));
    }

    bool can_apply(state::GameState&) const override
    {
        return true;
    }
};

BOOST_AUTO_TEST_CASE(GameEngine_start_game_test)
{
    state::GameState state;
    GameEngine::Engine engine;
    BOOST_CHECK_NO_THROW(engine.start_game());
}

BOOST_AUTO_TEST_CASE(GameEngine_start_turn_test)
{
    GameEngine::Engine engine;
    BOOST_CHECK_NO_THROW(engine.start_turn());
}

BOOST_AUTO_TEST_CASE(GameEngine_start_turn_game_over_test)
{
    GameEngine::Engine engine;
    state::GameState& state=engine.get_state();
    state.get_stone().set_position(state::Position(6,0));
    BOOST_CHECK_NO_THROW(engine.start_turn());
}

BOOST_AUTO_TEST_CASE(GameEngine_submit_action_test)
{
    GameEngine::Engine engine;
    DummyAction action;
    BOOST_CHECK_NO_THROW(engine.submit_action(action));

    // test with invalid action
    InvalidAction invalid_action;
    BOOST_CHECK_NO_THROW(engine.submit_action(invalid_action));

    GameEngine::EndTurnAction action2;
    BOOST_CHECK_NO_THROW(engine.submit_action(action2));
}

BOOST_AUTO_TEST_CASE(GameEngine_submit_action_game_over_test)
{
    GameEngine::Engine engine;
    state::GameState& state=engine.get_state();
    GameEngine::EndTurnAction action;
    state.get_stone().set_position(state::Position(6,0));
    BOOST_CHECK_NO_THROW(engine.submit_action(action));
}

BOOST_AUTO_TEST_CASE(GameEngine_submit_action_to_end_game_test)
{
    GameEngine::Engine engine;
    state::GameState& state=engine.get_state();
    state.get_stone().set_position(state::Position(5, 0));
    WinningAction action;
    BOOST_CHECK(engine.submit_action(action));
    BOOST_CHECK(engine.is_game_over());
}

BOOST_AUTO_TEST_CASE(GameEngine_end_turn_test)
{
    GameEngine::Engine engine;
    BOOST_CHECK_NO_THROW(engine.end_turn());
}

BOOST_AUTO_TEST_CASE(GameEngine_end_turn_game_over_test)
{
    GameEngine::Engine engine;
    state::GameState& state=engine.get_state();
    state.get_stone().set_position(state::Position(6,0));
    BOOST_CHECK_NO_THROW(engine.end_turn());
}

BOOST_AUTO_TEST_CASE(GameEngine_is_game_over_test)
{
    GameEngine::Engine engine;
    BOOST_CHECK(!engine.is_game_over());
}

BOOST_AUTO_TEST_CASE(GameEngine_auto_end_if_stuck_test)
{
    GameEngine::Engine engine;
    GameEngine::RuleEngine rules;
    state::GameState& state = engine.get_state();
    auto& warrior = state.get_current_player().get_warrior();

    warrior.set_place(state::Place::Hospital);
    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    auto actions = rules.possible_actions(state);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::HealAction>(actions),1);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),12);
    BOOST_CHECK_EQUAL(actions.size(),14);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions),1);
    const int initial_turn = state.get_turn();
    engine.auto_end_if_stuck();
    BOOST_CHECK_EQUAL(state.get_turn(), initial_turn);
}

BOOST_AUTO_TEST_CASE(GameEngine_auto_end_when_only_end_turn_available_test)
{
    GameEngine::Engine engine;
    state::GameState& state = engine.get_state();
    state.get_current_player().get_warrior().set_place(state::Place::Hospital);
    state.get_current_player().get_sorcerer().set_place(state::Place::Hospital);
    state.set_draw({});

    auto actions = engine.possible_actions();
    BOOST_REQUIRE_EQUAL(actions.size(),1);
    BOOST_CHECK(std::dynamic_pointer_cast<GameEngine::EndTurnAction>(actions[0]));

    const int initial_turn = state.get_turn();
    engine.auto_end_if_stuck();
    BOOST_CHECK_GT(state.get_turn(), initial_turn);
}

BOOST_AUTO_TEST_CASE(GameEngine_auto_end_game_over_test)
{
    GameEngine::Engine engine;
    state::GameState& state=engine.get_state();
    state.get_stone().set_position(state::Position(6,0));
    BOOST_CHECK_NO_THROW(engine.auto_end_if_stuck());
}

BOOST_AUTO_TEST_CASE(GameEngine_possible_actions_multiple_test)
{
    GameEngine::Engine engine;
    state::GameState& state = engine.get_state();
    auto& current_player = state.get_current_player();
    auto& warrior = current_player.get_warrior();
    auto& sorcerer = current_player.get_sorcerer();
    auto& opponent_warrior = state.get_players()[1].get_warrior();

    warrior.set_place(state::Place::Arena);
    warrior.set_position(state::Position(-5,5));
    sorcerer.set_place(state::Place::Arena);
    sorcerer.set_position(state::Position(2,-4));
    opponent_warrior.set_place(state::Place::Arena);
    opponent_warrior.set_position(state::Position(-5,4));
    state.set_draw({state::Dice::WARRIOR,state::Dice::WARRIOR,state::Dice::SORCERER});

    auto actions = engine.possible_actions();
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),8);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),1);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions),6);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions),1);
    BOOST_CHECK_EQUAL(actions.size(),16);

    state.get_dragon().set_position(state::Position(-4,4));
    actions = engine.possible_actions();
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions), 7);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions), 1);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions), 6);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions), 1);
    BOOST_CHECK_EQUAL(actions.size(), 15);

    warrior.set_place(state::Place::Hospital);
    actions=engine.possible_actions();
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),6);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions),7);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions),1);
    BOOST_CHECK_EQUAL(actions.size(),14);

    sorcerer.set_position(state::Position(3,-3));
    actions=engine.possible_actions();
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),6);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions),1);
    BOOST_CHECK_EQUAL(actions.size(),7);

    state.set_draw({state::Dice::WARRIOR,state::Dice::TRISKELL,state::Dice::TRISKELL});
    actions=engine.possible_actions();
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),5);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions),1);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::HealAction>(actions),1);
    BOOST_CHECK_EQUAL(actions.size(),7);

    state.set_draw({state::Dice::WARRIOR,state::Dice::WARRIOR,state::Dice::WARRIOR});
    actions=engine.possible_actions();
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions),1);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::HealAction>(actions),1);
    BOOST_CHECK_EQUAL(actions.size(),2);

    state.set_draw({state::Dice::SORCERER,state::Dice::SORCERER,state::Dice::SORCERER});
    sorcerer.set_place(state::Place::Cimetery);
    actions=engine.possible_actions();
    BOOST_CHECK_EQUAL(count_actions<GameEngine::MoveAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::AttackAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::CastAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::EndTurnAction>(actions),1);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::HealAction>(actions),0);
    BOOST_CHECK_EQUAL(count_actions<GameEngine::ReviveAction>(actions),1);
    BOOST_CHECK_EQUAL(actions.size(),2);
}

BOOST_AUTO_TEST_CASE(GameEngine_possible_actions_test)
{
    GameEngine::Engine engine;
    GameEngine::RuleEngine rules;
    BOOST_CHECK_NO_THROW(engine.possible_actions());
}

BOOST_AUTO_TEST_CASE(GameEngine_possible_actions_game_over_test)
{
    GameEngine::Engine engine;
    state::GameState& state=engine.get_state();
    state.get_stone().set_position(state::Position(6,0));
    BOOST_CHECK_NO_THROW(engine.possible_actions());
}