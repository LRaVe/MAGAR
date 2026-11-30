#include <iostream>

// The following lines are here to check that SFML is installed and working
#include <SFML/Graphics.hpp>

#include "client/Client.h"
#include "GameEngine/MoveAction.h"
// LCOV_EXCL_START
void testSFML() {
    sf::Texture texture;
}
// end of test SFML

#include <state.h>
#include "render.h"

using namespace std;
using namespace state;
using namespace render;

const int WINDOW_WIDTH = 1400;
const int WINDOW_HEIGHT = 800;

int main() {
    client::Client client;
    client.run();
    return 0;
}

// int argc,char* argv[]
/*
int main(){

    // Window
    // sf::RenderWindow window(sf::VideoMode::getDesktopMode(), "Magar : Le Dragon et la Pierre" );
    sf::RenderWindow window( sf::VideoMode( { WINDOW_WIDTH, WINDOW_HEIGHT } ), "Magar : Le Dragon et la Pierre" );
    window.setVerticalSyncEnabled(true);
    sf::View view(sf::FloatRect({0.f, 0.f}, {WINDOW_WIDTH, WINDOW_HEIGHT}));
    view.setCenter({100.f, 0.f});
    window.setView(view);

    // GameState
    GameState game_state = GameState();

    game_state.get_dragon().set_position(Position(2,-2));
    game_state.get_current_player().get_sorcerer().set_position(Position(0,0));
    game_state.get_current_player().get_warrior().set_position(Position(0,1));
    game_state.get_players()[1].get_sorcerer().set_place(state::Cimetery);
    game_state.get_players()[1].get_warrior().set_place(state::Cimetery);

    game_state.get_players()[2].get_sorcerer().set_position(Position(0,0));
    game_state.get_players()[2].get_warrior().set_position(Position(2,1));
    game_state.get_players()[2].get_sorcerer().set_place(state::Arena);
    game_state.get_players()[2].get_warrior().set_place(state::Arena);

    // Render State
    StateRender state_render = StateRender(window, game_state);

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed){
                window.close();
        } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::M) {
            auto& pawn = game_state.get_players()[2].get_sorcerer();
            GameEngine::MoveAction action(
                &pawn, pawn.get_position().neighbor(0));

            if (action.can_apply(game_state)) {
                action.execute(game_state);
            } else {
                std::cout << "Déplacement impossible : vérifiez le dé disponible.\n";
            }
        } else if (event.key.code == sf::Keyboard::R) {
            game_state.get_draw_dice().roll(3);
        }
    }
    }
        window.clear(sf::Color::White);
        state_render.render();
        window.display();
    }
    return 0;
}
*/
// LCOV_EXCL_END
