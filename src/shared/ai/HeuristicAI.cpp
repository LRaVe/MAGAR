#include  "ai/HeuristicAI.h"
using namespace ai;

#include "GameEngine/Engine.h"
#include <stdexcept>

void HeuristicAI::run(GameEngine::Engine& engine) {
    const auto actions = engine.possible_actions();

    if (!engine.submit_action(*actions.at(0))) {
        throw std::logic_error("RandomAI selected an action rejected by the engine");
    }
}
