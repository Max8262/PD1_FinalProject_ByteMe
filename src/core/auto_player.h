// auto_player.h
// A bot that plays the game the way a person would: by pressing keys. It is
// a developer tool: it plays on screen when the game is started with --bot,
// and the playtest tool (tools/playtest.cpp) uses it to play thousands of
// games without a window.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include "core/bot.h"
#include "core/game.h"

class AutoPlayer {
 public:
  // A daredevil crashes on purpose while a Tarnished Chip or invincibility
  // protects it. The playtest uses that to check the safety nets work.
  // `explicit` stops C++ from quietly turning a plain bool into an
  // AutoPlayer; `= false` is the value used when no argument is given.
  explicit AutoPlayer(bool daredevil = false);

  // The direction key to press this frame. False = press nothing.
  // `Direction& outKey` is an output parameter: the function writes the key
  // into the caller's variable. `const Game&` is read-only access to the
  // game without copying it.
  bool chooseKey(const Game& game, Direction& outKey) const;

  // What to do with a round's money: Keep half the time, otherwise bet a
  // colour, and now and then the green 0.
  RoundChoice chooseRound() const;

  // What to spin the slot machine for: usually the coin value.
  SlotTarget chooseSlotTarget() const;

  // One frame of steering.
  void playMoves(Game& game) const;

  // One frame of play including the gambling screens, answered right away.
  void play(Game& game) const;

 private:
  // Member variables end in `_`.
  BotOptions options_;  // How the path-finding in bot.h should behave.
  bool daredevil_;      // True = crash on purpose while protected.
};
