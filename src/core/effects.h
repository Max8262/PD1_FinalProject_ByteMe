// effects.h
// Timed status effects on the snake. Each effect is just a countdown;
// the Game class decides what an active effect means.
#pragma once

enum class EffectType {
  SpeedUp,
  SpeedDown,
  ReverseControl,
  Protection,      // A fatal hit respawns the snake instead (PRD 2.4).
  Invincible,      // Cannot die; walls simply block (PRD 3.1).
  Magnet,
  CoinMultiplier,  // Coins are worth more (PRD 2.8).
  GrowthBoost,     // Coins grow the snake more (PRD 4.2).
  ShrinkDrain,     // The snake keeps losing segments (PRD 4.2).
  CloudyEye,       // Only the area around the head is visible (PRD 3.3).
  MineImmunity,    // Corrupted blocks are smashed instead of deadly (PRD 3.3).
  Count,
};

const char* effectName(EffectType type);

class EffectTimers {
 public:
  // Starts an effect, or extends it if the new duration is longer.
  void start(EffectType type, float seconds);
  void clear(EffectType type);

  bool active(EffectType type) const { return remaining(type) > 0.0f; }
  float remaining(EffectType type) const;

  // Counts every running effect down by `dt` seconds.
  void update(float dt);

 private:
  float remaining_[static_cast<int>(EffectType::Count)] = {};
};
