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

// LCOV_EXCL_END
