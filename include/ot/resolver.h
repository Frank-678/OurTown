#pragma once

#include "ot/game.h"

namespace ot {

string resolvePlayerToken(const Game& game, string token);
string resolveHouseToken(const Game& game, string token);
string resolveLocationToken(const Game& game, string token);

} // namespace ot
