#include "core/casino.h"

#include <algorithm>

#include "core/random.h"

namespace {

// High-risk apple: chance of landing in the reward pool.
const float kRewardBaseChance = 0.50f;
const float kRewardChancePerLuck = 0.05f;
const float kRewardMaxChance = 0.85f;

// Sacrifice: chance of winning the bet.
const float kSacrificeBaseChance = 0.40f;
const float kSacrificeChancePerLuck = 0.05f;
const float kSacrificeMaxChance = 0.75f;

}  // namespace

const char* chanceOutcomeName(ChanceOutcome outcome) {
  switch (outcome) {
    case ChanceOutcome::GrowthBurst:    return "Growth burst";
    case ChanceOutcome::GrowthBoost:    return "Growth boost";
    case ChanceOutcome::CoinMultiplier: return "Coin multiplier";
    case ChanceOutcome::Invincibility:  return "Invincibility";
    case ChanceOutcome::Protection:     return "Protection";
    case ChanceOutcome::ShrinkBurst:    return "Shrink burst";
    case ChanceOutcome::ShrinkDrain:    return "Shrink drain";
  }
  return "";
}

ChanceResult drawLowRiskApple() {
  switch (randomInt(0, 2)) {
    case 0:  return {ChanceOutcome::GrowthBurst, randomInt(2, 4)};
    case 1:  return {ChanceOutcome::GrowthBoost, randomInt(2, 3)};
    default: return {ChanceOutcome::CoinMultiplier, randomInt(2, 3)};
  }
}

ChanceResult drawHighRiskApple(int luck, bool guaranteedReward) {
  const float rewardChance =
      std::min(kRewardMaxChance, kRewardBaseChance + kRewardChancePerLuck * luck);

  if (guaranteedReward || randomChance(rewardChance)) {
    if (randomChance(0.5f)) return {ChanceOutcome::Invincibility, 0};
    return {ChanceOutcome::Protection, 0};
  }

  if (randomChance(0.5f)) return {ChanceOutcome::ShrinkBurst, randomInt(2, 4)};
  return {ChanceOutcome::ShrinkDrain, 0};
}

SacrificeResult drawSacrifice(int stakedSegments, int luck) {
  const float winChance =
      std::min(kSacrificeMaxChance, kSacrificeBaseChance + kSacrificeChancePerLuck * luck);

  SacrificeResult result;
  result.won = randomChance(winChance);
  // A bigger stake pays out more.
  result.coinValueBonus = result.won ? 1 + stakedSegments / 3 : 0;
  return result;
}
