// game_stats.cpp
// The two functions declared in game_stats.h: naming a death cause and
// adding up the counters of several games.
#include "core/game_stats.h"

// Turns a death cause into text for the playtest report.
const char* deathCauseName(DeathCause cause) {
  switch (cause) {
    case DeathCause::None:           return "none";
    case DeathCause::OffMap:         return "fell off the map";
    case DeathCause::Wall:           return "hit a wall";
    case DeathCause::OwnBody:        return "bit itself";
  }
  return "";  // Never reached: the switch covers every cause.
}

// Adds the counters of one finished game to a running total. The playtest
// tool calls it after every game to build its report over thousands of games.
void GameStats::accumulate(const GameStats& other) {
  // Arrays have to be added entry by entry.
  for (int i = 0; i < kItemTypeCount; i++) itemsCollected[i] += other.itemsCollected[i];

  // Plain counters are simply added.
  magnetAbsorbed += other.magnetAbsorbed;
  portalTrips += other.portalTrips;
  protectionRespawns += other.protectionRespawns;
  for (int i = 0; i < kDeathCauseCount; i++) crashes[i] += other.crashes[i];
  invincibleBumps += other.invincibleBumps;


  for (int i = 0; i < kRoundChoiceCount; i++) {
    roundsWon[i] += other.roundsWon[i];
    roundsLost[i] += other.roundsLost[i];
  }
  for (int i = 0; i < 3; i++) slotSpins[i] += other.slotSpins[i];

  // deathCause is left alone: it describes one game and cannot be summed.
}
