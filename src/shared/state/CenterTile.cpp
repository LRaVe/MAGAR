#include <iostream>
using namespace std;

#include "state/CenterTile.h"

using namespace state;


CenterTile::CenterTile(Position pos) : Tile(pos) {

}

CenterTile::~CenterTile() {}

bool CenterTile::is_nested_tile() const {
    return true;
}
