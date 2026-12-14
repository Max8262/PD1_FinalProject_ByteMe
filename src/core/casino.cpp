// casino.cpp
// The gambling maths declared in casino.h.
#include "core/casino.h"

#include <cmath>  // std::pow, std::lround

#include "core/game_config.h"
#include "core/random.h"

// --- Coin worth ---------------------------------------------------------

int debtTier(int banked) {
  int tier = banked / config::kDebtTierSize;  // Whole tiers reached so far.
  if (tier < 0) tier = 0;
  if (tier > config::kDebtTiers - 1) tier = config::kDebtTiers - 1;
  return tier;
}

int coinWorth(int banked, float coinValue) {
  const int tier = debtTier(banked);
  // 10% more for every tier: base * 1.1 * 1.1 * ... (tier times).
  const float baseWorth = config::kBaseCoinWorth * std::pow(config::kCoinWorthGrowth, tier);
  // lround rounds to the nearest whole number.
  return static_cast<int>(std::lround(baseWorth * coinValue));
}

// --- Roulette wheel -----------------------------------------------------

int wheelNumber(int pocket) {
  // The order of the numbers round a European roulette wheel.
  static const int kOrder[kWheelPockets] = {
      0,  32, 15, 19, 4,  21, 2,  25, 17, 34, 6,  27, 13, 36, 11, 30, 8,  23, 10,
      5,  24, 16, 33, 1,  20, 14, 31, 9,  22, 18, 29, 7,  28, 12, 35, 3,  26};
  return kOrder[pocket];
}

PocketColor pocketColor(int number) {
  if (number == 0) return PocketColor::Green;

  // The 18 red numbers of a roulette wheel. Every other number is black.
  static const int kRedNumbers[18] = {1,  3,  5,  7,  9,  12, 14, 16, 18,
                                      19, 21, 23, 25, 27, 30, 32, 34, 36};
  for (int red : kRedNumbers) {
    if (number == red) return PocketColor::Red;
  }
  return PocketColor::Black;
}

const char* roundChoiceName(RoundChoice choice) {
  switch (choice) {
    case RoundChoice::Keep:  return "Keep";
    case RoundChoice::Red:   return "Red";
    case RoundChoice::Black: return "Black";
    case RoundChoice::Green: return "Green 0";
  }
  return "";  // Never reached: the switch covers every choice.
}

float roundPayout(RoundChoice choice) {
  switch (choice) {
    case RoundChoice::Keep:  return 1.0f;
    case RoundChoice::Red:   return config::kColorPayout;
    case RoundChoice::Black: return config::kColorPayout;
    case RoundChoice::Green: return config::kGreenPayout;
  }
  return 1.0f;
}

RoundResult playRound(RoundChoice choice, int roundMoney) {
  RoundResult result;
  result.choice = choice;
  result.roundMoney = roundMoney;

  // Keeping is safe: the money is banked as it is and the wheel is not spun.
  if (choice == RoundChoice::Keep) {
    result.banked = roundMoney;
    return result;
  }

  // The ball lands in one of the 37 pockets, each equally likely.
  result.pocket = randomInt(0, kWheelPockets - 1);
  result.number = wheelNumber(result.pocket);
  const PocketColor landed = pocketColor(result.number);

  // The bet wins when the ball's colour is the colour that was picked.
  result.won = (choice == RoundChoice::Red && landed == PocketColor::Red) ||
               (choice == RoundChoice::Black && landed == PocketColor::Black) ||
               (choice == RoundChoice::Green && landed == PocketColor::Green);

  // A win multiplies the round's money; a loss banks nothing.
  if (result.won) {
    result.banked = static_cast<int>(std::lround(roundMoney * roundPayout(choice)));
  } else {
    result.banked = 0;
  }
  return result;
}

// --- Slot machine -------------------------------------------------------

SlotResult spinSlotMachine(SlotTarget target) {
  SlotResult result;
  result.target = target;
  for (int i = 0; i < kSlotReels; i++) {
    result.reels[i] = randomInt(0, kSlotSymbols - 1);
  }

  // Compare the three reels with each other.
  const int a = result.reels[0];
  const int b = result.reels[1];
  const int c = result.reels[2];
  if (a == b && b == c) {
    result.outcome = SlotOutcome::Triple;
  } else if (a == b || b == c || a == c) {
    result.outcome = SlotOutcome::Pair;
  } else {
    result.outcome = SlotOutcome::NoMatch;
  }
  return result;
}
