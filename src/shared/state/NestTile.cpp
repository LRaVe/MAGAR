#include <iostream>
using namespace std;

#include "state/NestTile.h"

using namespace state;


NestTile::NestTile(Position pos) :  Tile(pos) {

}

NestTile::~NestTile() = default;

bool NestTile::is_nested_tile() const {
    return true;
}
