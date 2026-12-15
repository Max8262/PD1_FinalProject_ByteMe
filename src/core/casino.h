// casino.h
// The gambling rules of Freeplay, all in one place:
//   - what a Snake Dollar is worth,
//   - the roulette wheel the player may bet a round's money on,
//   - the slot machine that a Jackpot Apple spins.
// These functions only do the maths and roll the dice. The Game class
// (game.h) decides when they are used.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

// --- Coin worth ---------------------------------------------------------

// Which tenth of the Debt has been reached (0..9). Coins are worth 10% more
// in every tier.
int debtTier(int banked);

// Snake Dollars one coin pays: the base worth for the Debt tier, times the
// coin value of the current round (1.0 unless the slot machine raised it).
int coinWorth(int banked, float coinValue);

// --- Roulette wheel -----------------------------------------------------
// A casino wheel has 37 pockets: the numbers 1 to 36, half red and half
// black, and a single green 0.

// `inline constexpr`: a constant fixed at compile time that many files may
// include without clashing.
inline constexpr int wheelPockets = 37;

// `enum class` = a type with a fixed list of named values.
enum class PocketColor { Green, Red, Black };

// The colour of pocket `pocket` (0..36), going round the wheel: pocket 0 is
// green and the rest take turns being red and black.
PocketColor pocketColor(int pocket);

// What the player does with a round's money when the round ends.
enum class RoundChoice { Keep, Red, Black, Green };
inline constexpr int roundChoiceCount = 4;

const char* roundChoiceName(RoundChoice choice);

// What the round's money is multiplied by if the choice wins.
float roundPayout(RoundChoice choice);

// What would be banked if `choice` won with `roundMoney` in the pot. The
// roulette screen uses it to show the amount on each card.
int roundWinnings(RoundChoice choice, int roundMoney);

// The outcome of one round-end decision.
struct RoundResult {
  RoundChoice choice = RoundChoice::Keep;
  int pocket = 0;       // Where the ball landed (0..36 round the wheel).
  bool won = true;      // Keep always counts as won.
  int roundMoney = 0;   // What was at stake.
  int banked = 0;       // What was added to the player's savings.
};

// Spins the wheel for `choice` with `roundMoney` at stake.
RoundResult playRound(RoundChoice choice, int roundMoney);

// --- Slot machine -------------------------------------------------------
// Three reels, each stopping on one of four symbols. Every spin helps; the
// more reels match, the bigger the boost.

inline constexpr int slotReels = 3;
inline constexpr int slotSymbols = 4;

// What the player wants the slot machine to raise.
enum class SlotTarget { CoinValue, Percentage };

enum class SlotOutcome { NoMatch, Pair, Triple };
inline constexpr int slotOutcomeCount = 3;

// The outcome of one spin.
struct SlotResult {
  SlotTarget target = SlotTarget::CoinValue;
  int reels[slotReels] = {0, 0, 0};  // The symbol (0..3) each reel stopped on.
  SlotOutcome outcome = SlotOutcome::NoMatch;
};

// Spins the three reels.
SlotResult spinSlotMachine(SlotTarget target);
