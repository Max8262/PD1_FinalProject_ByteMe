// game_stats.cpp
// The two functions declared in game_stats.h: naming what the snake crashed
// into, and adding up the counters of several games.
#include "core/game_stats.h"

// Adds the counters of one finished game to a running total. The playtest
// tool calls it after every game to build its report over thousands of games.
void GameStats::accumulate(const GameStats& other) {
  // Arrays have to be added entry by entry.
  for (int i = 0; i < itemTypeCount; i++) itemsCollected[i] += other.itemsCollected[i];

  // Plain counters are simply added.
  magnetAbsorbed += other.magnetAbsorbed;
  portalTrips += other.portalTrips;
  protectionRespawns += other.protectionRespawns;
  for (int i = 0; i < crashCauseCount; i++) crashes[i] += other.crashes[i];
  invincibleBumps += other.invincibleBumps;


  for (int i = 0; i < roundChoiceCount; i++) {
    roundsWon[i] += other.roundsWon[i];
    roundsLost[i] += other.roundsLost[i];
  }
  for (int i = 0; i < slotOutcomeCount; i++) slotSpins[i] += other.slotSpins[i];

}
