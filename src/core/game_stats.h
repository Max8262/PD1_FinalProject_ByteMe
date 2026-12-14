// game_stats.h
// Counters of everything that happened during one game. The game itself
// never reads them; they exist so the playtest bot (tools/playtest.cpp) can
// prove that every mechanic was actually exercised.
#pragma once

#include "core/casino.h"
#include "core/item.h"

// What ended the game.
enum class DeathCause { None, OffMap, Wall, CorruptedBlock, OwnBody };

const char* deathCauseName(DeathCause cause);

struct GameStats {
  int itemsCollected[kItemTypeCount] = {};      // Indexed by ItemType.

  int magnetAbsorbed = 0;      // Items pulled in by the magnet.
  int portalTrips = 0;
  int levelUps = 0;
  int protectionRespawns = 0;  // Deaths prevented by Protection.
  int invincibleBumps = 0;     // Steps blocked by a wall while invincible.

  int corruptedSpawned = 0;
  int corruptedSmashed = 0;

  int molts = 0;
  int betsWon[kBetTierCount] = {};   // Indexed by BetTier.
  int betsLost[kBetTierCount] = {};

  int mapExpansions = 0;       // Comp mode: a reward spent on a bigger map.

  DeathCause deathCause = DeathCause::None;

  // Adds another game's counters to these (the death cause is not summed).
  void accumulate(const GameStats& other);
};
