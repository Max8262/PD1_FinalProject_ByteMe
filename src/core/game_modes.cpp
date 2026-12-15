// game_modes.cpp
// The setup of the Freeplay mode declared in game_modes.h.
#include "core/game_modes.h"

#include "core/game_config.h"

// Freeplay uses the default rules (see GameRules in game.h) on the map the
// player made.
GameSetup makeFreeplaySetup(const GameMap& map) {
  GameSetup setup;
  setup.map = map;
  setup.rules.goalScore = config::debt;  // Win back 1,000,000 Snake Dollars.
  return setup;
}
