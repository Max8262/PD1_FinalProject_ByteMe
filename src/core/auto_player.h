// auto_player.h
// A bot that plays the game the way a person would: by pressing keys. It is
// what plays in "Watch the Bot" on screen, and what the playtest tool
// (tools/playtest.cpp) uses to play thousands of games without a window.
#pragma once

#include "core/bot.h"
#include "core/game.h"

class AutoPlayer {
 public:
  // A daredevil crashes on purpose while a Tarnished Chip or invincibility
  // protects it. The playtest uses that to check the safety nets work.
  explicit AutoPlayer(bool daredevil = false);

  // The direction key to press this frame. False = press nothing.
  bool chooseKey(const Game& game, Direction& outKey) const;

  // Which bet to place: the mix the design doc assumes
  // (60% Safe Bet, 30% High Roller, 10% All-In).
  BetTier chooseBet() const;

  // One frame of steering, plus shedding skin at random moments.
  void playMoves(Game& game) const;

  // One frame of play including the bet menu, answered right away.
  void play(Game& game) const;

 private:
  BotOptions options_;
  bool daredevil_;
};
