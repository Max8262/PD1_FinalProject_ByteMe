// game_modes.h
// Builds the GameSetup (map + rules) for each game mode (PRD section 4).
// The app calls one of these functions and hands the result to a new Game.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include "core/game.h"

// Freeplay: every mechanic switched on, played on the player's own map.
// `const GameMap&` passes the map by reference (no copy is made on the way
// in) and promises not to change it.
GameSetup makeFreeplaySetup(const GameMap& map);

// Parkour: hand-made obstacle courses, no random boosters. Eat every coin.
// Levels are numbered from 0 to parkourLevelCount() - 1.
int parkourLevelCount();
const char* parkourLevelName(int level);
GameSetup makeParkourSetup(int level);
