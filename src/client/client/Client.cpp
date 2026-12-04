#include "client/Client.h"

#include "render/constant.hpp"
using namespace client;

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

    for (std::size_t i = 0; i < ui.action_buttons.size(); ++i) {
        const bool spell_button = i >= 5;
        const std::size_t row = spell_button ? i - 5 : i;
        ui.action_buttons[i] = sf::FloatRect(
            spell_button ? render::SPELL_BUTTON_X : render::ACTION_BUTTON_X,
            (spell_button ? render::SPELL_BUTTON_Y : render::ACTION_BUTTON_Y)
                + static_cast<float>(row) * (render::BUTTON_HEIGHT + render::BUTTON_GAP),
            render::BUTTON_WIDTH,
            render::BUTTON_HEIGHT);
    }
    for (std::size_t i = 0; i < ui.actor_buttons.size(); ++i) {
        ui.actor_buttons[i] = sf::FloatRect(
            render::ACTOR_BUTTON_X,
            render::ACTOR_BUTTON_Y
                + static_cast<float>(i) * (render::BUTTON_HEIGHT + render::BUTTON_GAP),
            render::ACTOR_BUTTON_WIDTH,
            render::BUTTON_HEIGHT);
    }
    ui.end_turn_button = sf::FloatRect(render::ACTOR_BUTTON_X, render::END_TURN_Y, render::ACTOR_BUTTON_WIDTH, render::BUTTON_HEIGHT);

    input.refresh();
}

Client::~Client() = default;

void Client::run() {
    while (window.isOpen()) {
        process_events();
        update();
        draw();
    }
}

void Client::process_events() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) window.close();
        else if (!engine.is_game_over()) {}
            input.handle_event(event);
    }
}

void Client::update() {
    //TO DO
}


void Client::draw() {
    window.clear(sf::Color::White);
    state_render.render();
    window.display();
}
