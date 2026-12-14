// game_stats.h
// Counters of everything that happened during one game. The game itself
// never reads them; they exist so the playtest bot (tools/playtest.cpp) can
// prove that every mechanic was actually exercised.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include "core/casino.h"
#include "core/item.h"

// What the snake crashed into. `enum class` = a type with a fixed list of
// named values, written as DeathCause::Wall and so on.
enum class DeathCause { None, OffMap, Wall, OwnBody };

// Number of death causes, used as an array size. Enum values are numbered
// from 0, so the last one plus 1 is the count; `static_cast<int>(...)`
// turns the enum value into that number. OwnBody must stay the last entry.
inline constexpr int kDeathCauseCount = static_cast<int>(DeathCause::OwnBody) + 1;

// The cause as text, for the playtest report.
const char* deathCauseName(DeathCause cause);

// A struct is a group of variables. `= 0` and `= {}` make every counter
// start at zero.
struct GameStats {
  int itemsCollected[kItemTypeCount] = {};      // Indexed by ItemType.

  int magnetAbsorbed = 0;      // Items pulled in by the magnet.
  int portalTrips = 0;         // Times the snake went through a Back Door.
  int protectionRespawns = 0;  // Crashes absorbed by a Tarnished Chip.
  int crashes[kDeathCauseCount] = {};  // Freeplay crashes that cost round money, by DeathCause.
  int invincibleBumps = 0;     // Steps blocked by a wall while invincible.


  int roundsWon[kRoundChoiceCount] = {};   // Round-end choices that banked money, by RoundChoice.
  int roundsLost[kRoundChoiceCount] = {};  // Round-end bets that lost the round's money.
  int slotSpins[3] = {};       // Slot machine results: no match, pair, triple.

  DeathCause deathCause = DeathCause::None;  // Parkour: what ended the attempt.

  // Adds another game's counters to these (the death cause is not summed).
  // `const GameStats&` passes the other stats by reference (no copy is
  // made) and promises not to change them.
  void accumulate(const GameStats& other);
};
