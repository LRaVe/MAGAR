#include "client/ClientInput.h"

#include "GameEngine/Engine.h"
#include "render/UIState.h"
using namespace client;


ClientInput::ClientInput(sf::RenderWindow& window, GameEngine::Engine& engine, render::UIState& ui_state) :
    window(window), engine(engine), ui_state(ui_state)
{

}

ClientInput::~ClientInput() = default;

void ClientInput::handle_event(const sf::Event& event) {

}

void ClientInput::refresh() {
    possible_actions = engine.possible_actions();
    ui_state.selected_type.reset();
    ui_state.selected_pawn = nullptr;
}
