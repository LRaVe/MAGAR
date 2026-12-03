#include "EndTurnAction.h"


namespace GameEngine {

    using namespace state;

    EndTurnAction::EndTurnAction() {
    }

    EndTurnAction::~EndTurnAction() = default;

    void EndTurnAction::execute(GameState& state) {

    }

    bool EndTurnAction::can_apply(GameState&) const {
        return true;
    }

}