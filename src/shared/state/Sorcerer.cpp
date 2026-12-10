#include "state/Sorcerer.h"

#include "PlayablePawn.h"

using namespace state;

Sorcerer::Sorcerer(Color color, Position position) 
    : PlayablePawn(color,position)
{
    this->set_attack(1);
}

Sorcerer::~Sorcerer() = default;

std::optional<Dice> Sorcerer::class_dice() const {
    return Dice::SORCERER;
}