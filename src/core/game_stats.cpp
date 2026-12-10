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
  for (int i = 0; i < kChanceOutcomeCount; i++) chanceOutcomes[i] += other.chanceOutcomes[i];

  magnetAbsorbed += other.magnetAbsorbed;
  portalTrips += other.portalTrips;
  levelUps += other.levelUps;
  protectionRespawns += other.protectionRespawns;
  invincibleBumps += other.invincibleBumps;

  corruptedSpawned += other.corruptedSpawned;
  corruptedSmashed += other.corruptedSmashed;

  molts += other.molts;
  forcedMolts += other.forcedMolts;
  sacrificesWon += other.sacrificesWon;
  sacrificesLost += other.sacrificesLost;

  mapTransformations += other.mapTransformations;
  mapRotations += other.mapRotations;
  mapExpansions += other.mapExpansions;
  mapShrinks += other.mapShrinks;
}
