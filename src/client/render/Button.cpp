#include "render/Button.h"
using namespace render;

Button::Button(sf::FloatRect bounds, std::string label) : bounds(bounds), label(std::move(label)) {

}

Button::Button() = default;

Button::~Button() = default;

