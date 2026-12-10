// game_modes.h
// Builds the GameSetup (map + rules) for each game mode (PRD section 4).
#pragma once

#include "core/game.h"

// Freeplay: every mechanic switched on, played on the player's own map.
GameSetup makeFreeplaySetup(const GameMap& map);

// Comp: one triangular half of a width x height grid. The bot's snake moves
// a little slower than the player's to keep the match fair.
GameSetup makeCompSetup(int width, int height, bool upperLeft, bool isBot);

// Parkour: hand-made obstacle courses, no random boosters. Eat every coin.
int parkourLevelCount();
const char* parkourLevelName(int level);
GameSetup makeParkourSetup(int level);
