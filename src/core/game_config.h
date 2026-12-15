// game_config.h
// Tuning values for the game rules, collected in one place so the game can
// be rebalanced without searching through the code. Durations and intervals
// are in seconds.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

// A namespace groups names together: outside this block the values are
// written as config::startLength and so on.
// `constexpr` means the value is fixed when the program is compiled.
namespace config {

// --- Snake ---
constexpr int startLength = 3;  // Segments at the start of a game and of every round.

// --- Item spawning ---
constexpr float boosterSpawnInterval = 4.0f;  // A new booster is tried this often.
constexpr float boosterLifetime = 12.0f;      // An uneaten booster disappears after this.
constexpr int maxBoosters = 4;                // Most boosters on the map at once.

// --- Booster effects ---
constexpr float speedDuration = 6.0f;    // Hot Streak and Cold Feet.
constexpr float speedUpFactor = 0.6f;    // Multiplies the time between steps.
constexpr float speedDownFactor = 1.6f;  // Same: above 1 means slower.
constexpr float reverseDuration = 6.0f;  // Crooked Dealer.
constexpr float protectionDuration = 15.0f;   // Tarnished Chip.
constexpr float respawnInvincibility = 3.0f;  // Cannot crash right after a respawn.
constexpr float magnetDuration = 8.0f;   // Chip Magnet.
constexpr int magnetRadius = 3;          // Manhattan distance to any segment.
constexpr int portalBaseDistance = 4;    // Plus half the snake's length.

// --- The Debt (Freeplay) ---
constexpr int debt = 1000000;           // Snake Dollars needed to win.
constexpr int debtTiers = 10;           // The Debt is split into ten equal parts.
constexpr int debtTierSize = debt / debtTiers;  // 100,000 Snake Dollars each.
constexpr float baseCoinWorth = 400.0f;  // A coin in tier 0 at coin value x1.
constexpr float coinWorthGrowth = 1.1f;   // Per Debt tier.

// --- Rounds and the roulette wheel ---
// The numbers come from the balance model (tools/balance_sim.cpp), tuned for
// a run of about 22 minutes.
constexpr int applesPerRound = 20;      // A round ends after this many normal apples.
constexpr float appleSpeedGain = 0.05f;  // Each apple eaten this round makes the snake 5% faster.
constexpr float colorPayout = 2.0f;     // Red or Black multiplies the round's money.
constexpr float greenPayout = 45.0f;    // So does the single green 0.

// --- Jackpot Apples and the slot machine ---
constexpr float jackpotSpawnChance = 1.0f / 90.0f;  // Rolled once a second: about one Jackpot Apple every 90 s.

// The Percentage: the chance that a new Snake Dollar appears, rolled once
// every coinSpawnInterval seconds. The slot machine can raise it.
constexpr int startPercentage = 15;
constexpr float coinSpawnInterval = 1.0f;  // Seconds between two rolls.
constexpr int maxCoinsOnMap = 5;           // No new Snake Dollar appears above this.
// Every spin helps. How much depends on how many reels match.
constexpr float slotSmallBoost = 1.3f;     // Coins pay this much more with no match...
constexpr float slotPairBoost = 1.6f;      // ...with a pair...
constexpr float slotTripleBoost = 2.0f;    // ...and with three of a kind.
constexpr float maxCoinBoost = 1000.0f;    // The boosts multiply up to this and no further.
constexpr int slotSmallPercent = 3;        // Percentage points gained with no match...
constexpr int slotPairPercent = 6;         // ...with a pair...
constexpr int slotTriplePercent = 9;       // ...and with three of a kind.
constexpr int maxPercentage = 100;         // The Percentage never goes above this.

// --- Messages ---
constexpr float announcementDuration = 2.5f;  // How long a message stays on screen.

}  // namespace config
