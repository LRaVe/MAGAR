#include "EndTurnAction.h"

#include "state/GameState.h"


namespace GameEngine {

    using namespace state;

    EndTurnAction::EndTurnAction() = default;

    EndTurnAction::~EndTurnAction() = default;

    void EndTurnAction::execute(GameState&) {}

    bool EndTurnAction::can_apply(GameState&) const {
        return true;
    }
}
