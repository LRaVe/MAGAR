#include "client/Client.h"

#include "render/constant.hpp"

#include <array>
#include <cstddef>

using namespace client;

namespace {

enum class PlayerType {
    RandomAI,
    HeuristicAI,
    Human
};
constexpr std::array<PlayerType, 4> AI_CONTROLLED_PLAYERS{PlayerType::RandomAI, PlayerType::RandomAI, PlayerType::HeuristicAI, PlayerType::Human};

bool is_ai_turn(GameEngine::Engine& engine) {
    const auto player_index =
        static_cast<std::size_t>(engine.get_state().get_turn())
        % AI_CONTROLLED_PLAYERS.size();
    return AI_CONTROLLED_PLAYERS[player_index] == PlayerType::RandomAI || AI_CONTROLLED_PLAYERS[player_index] == PlayerType::HeuristicAI;
}

}

const int WINDOW_WIDTH = 1400;
const int WINDOW_HEIGHT = 800;

Client::Client() :
    window(sf::RenderWindow( sf::VideoMode( { WINDOW_WIDTH, WINDOW_HEIGHT } ), "Magar : Le Dragon et la Pierre" )),
    state_render(window,engine.get_state(),ui),
    input(window,engine,ui)
{
    window.setVerticalSyncEnabled(true);
    sf::View view(sf::FloatRect({0.f, 0.f}, {WINDOW_WIDTH, WINDOW_HEIGHT}));
    view.setCenter({100.f, 0.f});
    window.setView(view);

    engine.start_turn();
    input.refresh();
}

Client::~Client() = default;

void Client::run() {
    while (window.isOpen()) {
        run_frame();
    }
}

void Client::run_frame() {
    process_events();
    update();
    draw();
}

void Client::process_events() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) window.close();
        else if (!engine.is_game_over()
            && !is_ai_turn(engine)) {
            input.handle_event(event);
        }
    }
}

void Client::update() {
    if (engine.is_game_over()) {
        return;
    }

    if (!is_ai_turn(engine)) {
        ai_action_clock.restart();
        return;
    }

    if (ai_action_clock.getElapsedTime() < sf::milliseconds(400)) {
        return;
    }

    ai_action_clock.restart();
    if (AI_CONTROLLED_PLAYERS[static_cast<std::size_t>(engine.get_state().get_turn()) % AI_CONTROLLED_PLAYERS.size()] == PlayerType::RandomAI)
        random_ai.run(engine);
    else
        heuristic_ai.run(engine);
    input.refresh();
}


void Client::draw() {
    window.clear(sf::Color::White);
    state_render.render();
    window.display();
}
