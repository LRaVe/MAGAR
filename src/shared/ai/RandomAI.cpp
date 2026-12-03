#include "RandomAI.h"

#include<random>

namespace ai {
    RandomAI::RandomAI() = default;

    RandomAI::~RandomAI() = default;

    int RandomAI::choose_action_index(int action_count) {
        if (action_count <= 0) {
            return -1; // No actions available
        }

        static thread_local std::mt19937 generator(std::random_device{}());
        std::uniform_int_distribution<int> distribution(0, action_count - 1);
        return distribution(generator);
        }

    void RandomAI::run() {
        
    
    }

}