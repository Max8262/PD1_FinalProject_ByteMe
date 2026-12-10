// casino.h
// Every random draw that decides a reward or a penalty lives here, so the
// odds of the game can be read (and tuned) in one place.
#pragma once

// What a Chance Apple can do (PRD 4.2).
enum class ChanceOutcome {
  // Ordinary rewards (low-risk apple)
  GrowthBurst,     // Grow by `magnitude` segments right away.
  GrowthBoost,     // Coins grow the snake x`magnitude` for a while.
  CoinMultiplier,  // Coins are worth x`magnitude` for a while.
  // Better rewards (high-risk apple)
  Invincibility,
  Protection,
  // Slightly worse penalties (high-risk apple)
  ShrinkBurst,     // Lose `magnitude` segments right away.
  ShrinkDrain,     // Keep losing segments for a while.
};

// Number of outcomes. ShrinkDrain must stay the last entry of ChanceOutcome.
inline constexpr int kChanceOutcomeCount = static_cast<int>(ChanceOutcome::ShrinkDrain) + 1;

const char* chanceOutcomeName(ChanceOutcome outcome);

struct ChanceResult {
  ChanceOutcome outcome;
  int magnitude;
};

ChanceResult drawLowRiskApple();

// `luck` (level - 1) raises the chance of a reward. With `guaranteedReward`
// the penalty pool is skipped entirely (the molting benefit, PRD 3.3).
ChanceResult drawHighRiskApple(int luck, bool guaranteedReward);

// High-Risk Sacrifice (PRD 3.2): snake length is the stake.
struct SacrificeResult {
  bool won;
  int coinValueBonus;  // Added permanently to the value of a coin on a win.
};

SacrificeResult drawSacrifice(int stakedSegments, int luck);
