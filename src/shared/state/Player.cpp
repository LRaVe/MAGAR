#include "state/Player.h"
using namespace state;

// constructor's attributes are: color, warrior, sorcerer, ai_controlled
Player::Player(Color color, Position warrior_position, Position sorcerer_position) : 
    color(color),
    warrior(color, warrior_position),
    sorcerer(color, sorcerer_position),
    ai_controlled(false) {}

Player::~Player() {}

Warrior& Player::get_warrior() {
    return warrior;
}

Sorcerer& Player::get_sorcerer() {
    return sorcerer;
}

Color Player::getColor() {
    return color;
}

bool Player::is_ai_controlled() const {
    return ai_controlled;
}

void Player::set_ai_controlled(bool ai_controlled) {
    this->ai_controlled = ai_controlled;
}