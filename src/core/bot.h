// bot.h
// Path-finding for a computer-controlled snake. AutoPlayer (auto_player.h)
// builds the developer test bot on top of it.
#pragma once

#include "core/game.h"

struct BotOptions {
  // Go after every item on the map (boosters, XP, portals) and, while immune,
  // corrupted blocks too. Off: only coins and Jackpot Apples are targets.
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
Direction chooseBotDirection(const Game& game, const BotOptions& options = {});
