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
constexpr float kAppleSpawnInterval = 6.0f;
constexpr float kAppleLifetime = 15.0f;
constexpr int kMaxApples = 2;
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

// --- Chance Apple outcomes ---
constexpr float kAppleInvincibility = 5.0f;
constexpr float kCoinMultiplierDuration = 10.0f;
constexpr float kGrowthBoostDuration = 10.0f;
constexpr float kShrinkDrainDuration = 8.0f;
constexpr float kShrinkDrainInterval = 2.0f;  // One segment lost per interval.

// --- Corrupted blocks ---
constexpr float kHungerLimit = 8.0f;          // Time without eating per block.
constexpr int kCorruptedMinHeadDistance = 4;  // Never spawn right in front.
constexpr float kCorruptedMaxShare = 0.15f;   // Of the map's cells.

// --- Dynamic map events ---
constexpr int kMapEventMinDelay = 25;
constexpr int kMapEventMaxDelay = 35;
constexpr float kMapEventWarning = 3.0f;  // Heads-up before the event hits.
constexpr float kForcedMoltChance = 0.2f;
constexpr int kMinFloorAfterShrink = 25;

// --- Molting ---
constexpr float kMoltCooldown = 20.0f;
constexpr float kMoltBaseDuration = 4.0f;
constexpr float kMoltDurationPerLevel = 1.0f;
constexpr float kMoltMaxDuration = 10.0f;
constexpr float kMineImmunityBonus = 3.0f;  // Outlasts the cloudy-eye period.
constexpr int kFogRadius = 3;               // Visible cells around the head.

// --- High-risk sacrifice ---
constexpr int kSacrificeMinLength = 6;  // A third of the length is staked.

// --- Comp mode ---
constexpr int kRewardStake = 3;  // Points a reward adds to the jackpot.
constexpr float kJackpotWinChance = 0.3f;

// --- Messages ---
constexpr float kAnnouncementDuration = 2.5f;

}  // namespace config
