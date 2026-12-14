// game_config.h
// Tuning values for the game rules, collected in one place so the game can
// be rebalanced without searching through the code. Durations and intervals
// are in seconds.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

// A namespace groups names together: outside this block the values are
// written as config::kStartLength and so on.
// `constexpr` means the value is fixed when the program is compiled.
namespace config {

// --- Snake ---
constexpr int kStartLength = 3;     // Segments at the start of a game.
constexpr int kMinSnakeLength = 2;  // Shrinking never goes below this.

// --- Item spawning ---
constexpr float kBoosterSpawnInterval = 4.0f;  // A new booster is tried this often.
constexpr float kBoosterLifetime = 12.0f;      // An uneaten booster disappears after this.
constexpr int kMaxBoosters = 4;                // Most boosters on the map at once.
constexpr float kXpSpawnInterval = 9.0f;       // A new VIP Point is tried this often.
constexpr float kXpLifetime = 12.0f;           // An uneaten VIP Point disappears after this.
constexpr int kVipPointPercent = 1;             // Each VIP Point adds this to the Percentage.

// --- Booster effects ---
constexpr float kSpeedDuration = 6.0f;    // Hot Streak and Cold Feet.
constexpr float kSpeedUpFactor = 0.6f;    // Multiplies the time between steps.
constexpr float kSpeedDownFactor = 1.6f;  // Same: above 1 means slower.
constexpr float kReverseDuration = 6.0f;  // Crooked Dealer.
constexpr float kProtectionDuration = 15.0f;   // Tarnished Chip.
constexpr float kRespawnInvincibility = 3.0f;  // Cannot crash right after a respawn.
constexpr float kMagnetDuration = 8.0f;   // Chip Magnet.
constexpr int kMagnetRadius = 3;          // Manhattan distance to any segment.
constexpr int kPortalBaseDistance = 4;    // Plus half the snake's length.

// --- The Debt (Freeplay) ---
constexpr int kDebt = 1000000;           // Snake Dollars needed to win.
constexpr int kDebtTiers = 10;           // The Debt is split into ten equal parts.
constexpr int kDebtTierSize = kDebt / kDebtTiers;  // 100,000 Snake Dollars each.
constexpr float kBaseCoinWorth = 800.0f;  // A coin in tier 0 at coin value x1.
constexpr float kCoinWorthGrowth = 1.1f;   // Per Debt tier.

// --- Rounds and the roulette wheel ---
// The numbers come from the balance model (tools/balance_sim.cpp), tuned for
// a run of about 22 minutes.
constexpr int kApplesPerRound = 20;      // A round ends after this many normal apples.
constexpr float kColorPayout = 2.5f;     // Red or Black multiplies the round's money.
constexpr float kGreenPayout = 45.0f;    // So does the single green 0.
constexpr int kCrashRoundDivisor = 2;    // A crash costs half of the round's unbanked money.

// --- Jackpot Apples and the slot machine ---
constexpr int kApplesPerJackpot = 10;       // A Jackpot Apple appears after this many normal apples.

// The Percentage: the chance that a new Snake Dollar appears, rolled once
// every kCoinSpawnInterval seconds. The slot machine can raise it.
constexpr int kStartPercentage = 30;
constexpr float kCoinSpawnInterval = 1.0f;  // Seconds between two rolls.
constexpr int kMaxCoinsOnMap = 5;           // No new Snake Dollar appears above this.
// Every spin helps. How much depends on how many reels match.
constexpr float kSlotSmallBoost = 1.25f;    // Next round's coin value with no match...
constexpr float kSlotPairBoost = 1.5f;      // ...with a pair...
constexpr float kSlotTripleBoost = 3.0f;    // ...and with three of a kind.
constexpr int kSlotSmallPercent = 5;        // Percentage points gained with no match...
constexpr int kSlotPairPercent = 10;        // ...with a pair...
constexpr int kSlotTriplePercent = 25;      // ...and with three of a kind.
constexpr int kMaxPercentage = 100;         // The Percentage never goes above this.

// --- Messages ---
constexpr float kAnnouncementDuration = 2.5f;  // How long a message stays on screen.

}  // namespace config
