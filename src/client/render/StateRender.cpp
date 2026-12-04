#include "render/StateRender.h"

#include "BoardLayer.h"
#include "DiceLayer.h"
#include "PawnLayer.h"
#include "TurnLayer.h"
using namespace render;
#include <state/GameState.h>

StateRender::StateRender (sf::RenderWindow& window, state::GameState& GameState, UIState& uiState) :
    window(window), currentState(GameState), uiState(uiState)
{
    layers.push_back(std::make_shared<TurnLayer>());
    layers.push_back(std::make_shared<DiceLayer>());
    layers.push_back(std::make_shared<BoardLayer>());
    layers.push_back(std::make_shared<PawnLayer>());
}

StateRender::~StateRender () = default;

void StateRender::setCurrentState(state::GameState& newState) {
    currentState = newState;
}

void StateRender::render() {
    for (const std::shared_ptr<Layer>& layer : layers){
        layer->render(window, currentState);
    }
    uiLayer.render(window, uiState);
}
