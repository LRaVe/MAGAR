#include "RandomAI.h"
#include "GameEngine/Engine.h"

#include <cstddef>
#include <random>
#include <stdexcept>

namespace ai {

int RandomAI::choose_action_index(int action_count) {
    if (action_count <= 0) {
        return -1;
    }

    static thread_local std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> distribution(0, action_count - 1);
    return distribution(generator);
}

void RandomAI::run(GameEngine::Engine& engine) {
    const auto actions = engine.possible_actions();
    const int action_index = choose_action_index(static_cast<int>(actions.size()));
    if (action_index < 0) {
        return;
    }

    if (!engine.submit_action(*actions.at(static_cast<std::size_t>(action_index)))) {
        throw std::logic_error("RandomAI selected an action rejected by the engine");
    }
}

}
