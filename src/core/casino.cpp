#include "core/casino.h"

#include <algorithm>
#include <cmath>

#include "core/game_config.h"
#include "core/random.h"

namespace {

const float kLadder[kCoinValueRungs] = {1.0f, 1.5f, 2.0f, 3.0f, 5.0f, 8.0f};

// VIP levels: +2% win chance per level above the first, at most +10%.
const float kWinChancePerVipLevel = 0.02f;
const float kMaxVipBonus = 0.10f;

}  // namespace

float coinValueMultiplier(int rung) {
  return kLadder[std::clamp(rung, 0, kCoinValueRungs - 1)];
}

int debtTier(int score) {
  return std::clamp(score / config::kDebtTierSize, 0, config::kDebtTiers - 1);
}

int coinWorth(int score, int rung) {
  const float baseWorth =
      config::kBaseCoinWorth * std::pow(config::kCoinWorthGrowth, debtTier(score));
  return static_cast<int>(std::lround(baseWorth * coinValueMultiplier(rung)));
}

const char* betTierName(BetTier tier) {
  switch (tier) {
    case BetTier::Safe:       return "Safe Bet";
    case BetTier::HighRoller: return "High Roller";
    case BetTier::AllIn:      return "All-In";
  }
  return "";
}

int betRungs(BetTier tier) {
  switch (tier) {
    case BetTier::Safe:       return 1;
    case BetTier::HighRoller: return 2;
    case BetTier::AllIn:      return 3;
  }
  return 0;
}

float betWinChance(BetTier tier, int vipLevel) {
  float chance = 0.0f;
  switch (tier) {
    case BetTier::Safe:       chance = 0.55f; break;
    case BetTier::HighRoller: chance = 0.50f; break;
    case BetTier::AllIn:      chance = 0.45f; break;
  }
  const float vipBonus = std::min(kMaxVipBonus, kWinChancePerVipLevel * (vipLevel - 1));
  return chance + vipBonus;
}

bool drawBet(BetTier tier, int vipLevel) {
  return randomChance(betWinChance(tier, vipLevel));
}
