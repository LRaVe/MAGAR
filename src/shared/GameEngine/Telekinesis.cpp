#include "GameEngine/Telekinesis.h"
#include "state/GameState.h"
#include <algorithm>
#include <cmath>

namespace GameEngine {
using namespace state;

Telekinesis::Telekinesis(const Position& destination) : Spell(), destination(destination) {}

Telekinesis::~Telekinesis() = default;

int Telekinesis::get_nb_of_dice(GameState& state) {
    return state.is_someone_at(state.get_stone().get_position()) ? 3 : 1;
}

std::vector<Position> Telekinesis::ListOfMoves(GameState& state) const {
    Position stone_pos = state.get_stone().get_position();
    std::vector<Position> possible_moves;

    for (Position& neighbor : stone_pos.neighbors()) {
        if (Board::is_on_board(neighbor)) possible_moves.push_back(neighbor);
    }

    const auto current_color = state.get_current_player().getColor();

    if (Board::is_camp_entry(current_color, stone_pos)) possible_moves.push_back(Board::camp_info_for(current_color).cell);

    return possible_moves;
}

void Telekinesis::execute(GameState& state) const {
        state.get_stone().set_position(this->destination);
}

}