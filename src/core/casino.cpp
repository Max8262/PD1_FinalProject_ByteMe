// casino.cpp
// The gambling maths declared in casino.h: what a Snake Dollar is worth,
// the layout of the roulette wheel and the result of a bet on it, and the
// spin of the slot machine. Nothing here draws anything or knows about the
// snake; game.cpp calls these functions and applies the results.
#include "core/casino.h"

#include <algorithm>  // std::min
#include <cmath>      // std::pow, std::lround

#include "core/game_config.h"
#include "core/random.h"

// The most one win may bank (a billion). It only matters for absurdly large
// pots and keeps the result inside what an int can hold.
const double maxBanked = 1000000000.0;

// --- Coin worth ---------------------------------------------------------

int debtTier(int banked) {
  int tier = banked / config::debtTierSize;  // Whole tiers reached so far.
  if (tier < 0) tier = 0;
  if (tier > config::debtTiers - 1) tier = config::debtTiers - 1;
  return tier;
}

int coinWorth(int banked, float coinValue) {
  const int tier = debtTier(banked);
  // 10% more for every tier: base * 1.1 * 1.1 * ... (tier times).
  const float baseWorth = config::baseCoinWorth * std::pow(config::coinWorthGrowth, tier);
  // lround rounds to the nearest whole number.
  return static_cast<int>(std::lround(baseWorth * coinValue));
}

// --- Roulette wheel -----------------------------------------------------


// <AI assisted>
PocketColor pocketColor(int pocket) {
  if (pocket == 0) return PocketColor::Green;

  // `%` gives the remainder of a division: odd pockets are red, even ones
  // black. That makes 18 of each, taking turns round the wheel.
  if (pocket % 2 == 1) return PocketColor::Red;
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
    case RoundChoice::Red:   return config::colorPayout;
    case RoundChoice::Black: return config::colorPayout;
    case RoundChoice::Green: return config::greenPayout;
  }
  return 1.0f;
}

int roundWinnings(RoundChoice choice, int roundMoney) {
  // The sum is done in `double` (a more exact decimal type than float) and
  // capped, so even an enormous pot cannot produce a number too big for an
  // int. lround rounds to the nearest whole Snake Dollar.
  const double winnings = static_cast<double>(roundMoney) * roundPayout(choice);
  return static_cast<int>(std::lround(std::min(winnings, maxBanked)));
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
  result.pocket = randomInt(0, wheelPockets - 1);
  const PocketColor landed = pocketColor(result.pocket);

  // The bet wins when the ball's colour is the colour that was picked.
  result.won = (choice == RoundChoice::Red && landed == PocketColor::Red) ||
               (choice == RoundChoice::Black && landed == PocketColor::Black) ||
               (choice == RoundChoice::Green && landed == PocketColor::Green);

  // A win multiplies the round's money; a loss banks nothing.
  if (result.won) {
    result.banked = roundWinnings(choice, roundMoney);
  } else {
    result.banked = 0;
  }
  return result;
}

// slot machine

SlotResult spinSlotMachine(SlotTarget target) {
  SlotResult result;
  result.target = target;
  for (int i = 0; i < slotReels; i++) {
    result.reels[i] = randomInt(0, slotSymbols - 1);
  }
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
