// effects.h
// Timed status effects on the snake. Each effect is just a countdown;
// the Game class decides what an active effect means.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

// The effects that can be running. `enum class` = a type with a fixed list
// of named values, written as EffectType::SpeedUp and so on. The comments
// give the name shown on screen.
enum class EffectType {
  SpeedUp,         // Hot Streak: the snake moves faster.
  SpeedDown,       // Cold Feet: the snake moves slower.
  ReverseControl,  // Crooked Dealer: the direction keys are swapped.
  Protection,      // Tarnished Chip: a crash costs nothing, the snake just respawns.
  Invincible,      // Ace in the Coil: cannot crash; the map edge simply blocks.
                   // Given for a few seconds after every respawn.
  Magnet,          // Chip Magnet: nearby Snake Dollars are pulled in.
  Count,           // Not an effect: because it is last, it equals the number of effects.
};

// The effect's name as shown on screen.
const char* effectName(EffectType type);

// One countdown timer per effect type.
class EffectTimers {
 public:
  // Starts an effect, or extends it if the new duration is longer.
  void start(EffectType type, float seconds);

  // Stops an effect right away.
  void clear(EffectType type);

  // An effect is active while it has time left. The `const` after the
  // brackets promises that the function does not change the timers.
  bool active(EffectType type) const { return remaining(type) > 0.0f; }

  // Seconds left on an effect (0 when it is not running).
  float remaining(EffectType type) const;

  // How much of the effect is left, from 1 (just started) down to 0 (over).
  // Used to draw the effect's countdown bar.
  float fraction(EffectType type) const;

  // Counts every running effect down by `dt` seconds.
  void update(float dt);

 private:
  // Seconds left for each effect, indexed by the effect's number.
  // `static_cast<int>(EffectType::Count)` turns Count into that number of
  // entries, and `= {}` starts them all at 0. The `_` at the end of the name
  // marks a member variable.
  float remaining_[static_cast<int>(EffectType::Count)] = {};

  // How long each effect was started for, to work out the fraction left.
  float duration_[static_cast<int>(EffectType::Count)] = {};
};
