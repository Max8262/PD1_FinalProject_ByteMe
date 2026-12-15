// bot.h
// Path-finding for a computer-controlled snake. AutoPlayer (auto_player.h)
// builds the developer test bot on top of it. Players never meet the bot in
// a normal game; it is a tool for testing.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include "core/game.h"

// Switches that change how careful and how greedy the bot is.
struct BotOptions {
  // Go after every item on the map, boosters and portals included. Off: only
  // Snake Dollars, apples and Jackpot Apples are targets.
  bool seekAllItems = false;

  // Refuse to enter a pocket with less room than the snake is long, when
  // there is a roomier way to go. Makes the bot survive much longer.
  bool avoidDeadEnds = false;
};

// Picks the direction the bot wants the snake to move in next: the first
// step of the shortest safe path to the nearest target. With no target in
// reach it just tries to stay alive.
//
// The result is a direction on the map. A caller steering through
// Game::steer() must flip it while Reverse Control is active.
//
// `const Game&` passes the game by reference (no copy is made) and promises
// not to change it. `options = {}` is a default value: a caller that leaves
// the second argument out gets a BotOptions with both switches off.
Direction chooseBotDirection(const Game& game, const BotOptions& options = {});
