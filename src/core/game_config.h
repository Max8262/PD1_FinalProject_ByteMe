// game_config.h
// Tuning values for the game rules. Durations and intervals are in seconds.
#pragma once

namespace config {

// --- Snake ---
constexpr int kStartLength = 3;
constexpr int kMinSnakeLength = 2;  // Shrinking never goes below this.

// --- Item spawning ---
constexpr float kBoosterSpawnInterval = 4.0f;
constexpr float kBoosterLifetime = 12.0f;
constexpr int kMaxBoosters = 4;
constexpr float kRewardSpawnInterval = 6.0f;  // Comp mode rewards.
constexpr float kRewardLifetime = 15.0f;
constexpr int kMaxRewards = 2;
constexpr float kXpSpawnInterval = 9.0f;
constexpr float kXpLifetime = 12.0f;
constexpr int kXpPerLevel = 3;

// --- Booster effects ---
constexpr float kSpeedDuration = 6.0f;
constexpr float kSpeedUpFactor = 0.6f;    // Multiplies the time between steps.
constexpr float kSpeedDownFactor = 1.6f;
constexpr float kReverseDuration = 6.0f;
constexpr float kProtectionDuration = 15.0f;
constexpr float kRespawnInvincibility = 3.0f;
constexpr float kMagnetDuration = 8.0f;
constexpr int kMagnetRadius = 3;          // Manhattan distance to any segment.
constexpr int kPortalBaseDistance = 4;    // Plus half the snake's length.

// --- Corrupted blocks ---
constexpr float kHungerLimit = 8.0f;          // Time without eating per block.
constexpr int kCorruptedMinHeadDistance = 4;  // Never spawn right in front.
constexpr float kCorruptedMaxShare = 0.15f;   // Of the map's cells.

// --- Molting ---
constexpr float kMoltCooldown = 20.0f;
constexpr float kMoltBaseDuration = 4.0f;
constexpr float kMoltDurationPerLevel = 1.0f;
constexpr float kMoltMaxDuration = 10.0f;
constexpr int kMoltShedDivisor = 3;         // Shedding skin drops a third of the length.
constexpr float kMineImmunityBonus = 3.0f;  // Outlasts the cloudy-eye period.
constexpr int kFogRadius = 3;               // Visible cells around the head.

// --- The Debt (Freeplay) ---
constexpr int kDebt = 1000000;          // Snake Dollars needed to win.
constexpr int kDebtTiers = 10;
constexpr int kDebtTierSize = kDebt / kDebtTiers;
constexpr float kBaseCoinWorth = 500.0f;  // A coin in tier 0 at Coin Value x1.
constexpr float kCoinWorthGrowth = 1.1f;  // Per Debt tier.

// --- Jackpot Apples and bets ---
constexpr int kJackpotMinDelay = 12;      // Wait after one is eaten before the
constexpr int kJackpotMaxDelay = 36;      // next appears (about one bet per 30 s).
constexpr float kBetDecisionTime = 3.0f;  // No pick in time = Safe Bet.
constexpr int kAllInStakeDivisor = 3;     // All-In stakes a third of the length.

// --- Comp mode ---
constexpr int kRewardStake = 3;  // Points a reward adds to the jackpot.
constexpr float kJackpotWinChance = 0.3f;

// --- Messages ---
constexpr float kAnnouncementDuration = 2.5f;

}  // namespace config
