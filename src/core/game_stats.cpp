#include "core/game_stats.h"

const char* deathCauseName(DeathCause cause) {
  switch (cause) {
    case DeathCause::None:           return "none";
    case DeathCause::OffMap:         return "fell off the map";
    case DeathCause::Wall:           return "hit a wall";
    case DeathCause::CorruptedBlock: return "hit a corrupted block";
    case DeathCause::OwnBody:        return "bit itself";
  }
  return "";
}

void GameStats::accumulate(const GameStats& other) {
  for (int i = 0; i < kItemTypeCount; i++) itemsCollected[i] += other.itemsCollected[i];

  magnetAbsorbed += other.magnetAbsorbed;
  portalTrips += other.portalTrips;
  levelUps += other.levelUps;
  protectionRespawns += other.protectionRespawns;
  invincibleBumps += other.invincibleBumps;

  corruptedSpawned += other.corruptedSpawned;
  corruptedSmashed += other.corruptedSmashed;

  molts += other.molts;
  for (int i = 0; i < kBetTierCount; i++) {
    betsWon[i] += other.betsWon[i];
    betsLost[i] += other.betsLost[i];
  }

  mapExpansions += other.mapExpansions;
}
