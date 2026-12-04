#include "render/UIState.h"

#include <optional>
using namespace render;

#include <SFML/System.hpp>

UIState::UIState() {
    selected_position = std::nullopt;
    highlighted_cells = {};
}

UIState::~UIState() = default;


void UIState::clear_selection(){
    highlighted_cells.clear();
}
