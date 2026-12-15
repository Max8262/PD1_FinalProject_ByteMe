// game_stats.h
// Counters of everything that happened during one game. The game itself
// never reads them; they exist so the playtest bot (tools/playtest.cpp) can
// prove that every mechanic was actually exercised.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include "core/casino.h"
#include "core/item.h"

// What the snake crashed into. `enum class` = a type with a fixed list of
// named values, written as CrashCause::OffMap and so on.
enum class CrashCause { OffMap, OwnBody };

// Number of crash causes, used as an array size. Enum values are numbered
// from 0, so the last one plus 1 is the count; `static_cast<int>(...)`
// turns the enum value into that number. OwnBody must stay the last entry.
inline constexpr int crashCauseCount = static_cast<int>(CrashCause::OwnBody) + 1;


// A struct is a group of variables. `= 0` and `= {}` make every counter
// start at zero.
struct GameStats {
  int itemsCollected[itemTypeCount] = {};      // Indexed by ItemType.

  int magnetAbsorbed = 0;      // Snake Dollars pulled in by the magnet.
  int portalTrips = 0;         // Times the snake went through a Back Door.
  int protectionRespawns = 0;  // Crashes absorbed by a Tarnished Chip.
  int crashes[crashCauseCount] = {};  // Crashes that cost round money, by CrashCause.
  int invincibleBumps = 0;     // Steps blocked by the map edge while invincible.


  int roundsWon[roundChoiceCount] = {};   // Round-end choices that banked money, by RoundChoice.
  int roundsLost[roundChoiceCount] = {};  // Round-end bets that lost the round's money.
  int slotSpins[slotOutcomeCount] = {};  // Slot machine results, by SlotOutcome.


  // Adds another game's counters to these.
  // `const GameStats&` passes the other stats by reference (no copy is
  // made) and promises not to change them.
  void accumulate(const GameStats& other);
};
