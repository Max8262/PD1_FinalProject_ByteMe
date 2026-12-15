// game_modes.h
// Builds the GameSetup (map + rules) that a Freeplay game starts from.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include "core/game.h"

// Freeplay: the game's rules on the player's own map.
// `const GameMap&` passes the map by reference (no copy is made on the way
// in) and promises not to change it.
GameSetup makeFreeplaySetup(const GameMap& map);
