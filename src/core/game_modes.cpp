#include "core/game_modes.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

// --- Parkour levels -------------------------------------------------------
// Legend:  '#' wall   '.' floor   'S' snake start   'C' coin   ' ' empty
// Corridors never dead-end: a snake cannot turn around in a one-wide lane.

struct ParkourLevel {
  const char* name;
  std::vector<std::string> rows;
};

const std::vector<ParkourLevel>& parkourLevels() {
  static const std::vector<ParkourLevel> levels = {
      {"Pillars",
       {
           "#################",
           "#S..............#",
           "#.#.#.#.#.#.#.#.#",
           "#...C.......C...#",
           "#.#.#.#.#.#.#.#.#",
           "#.......C.......#",
           "#.#.#.#.#.#.#.#.#",
           "#...C.......C...#",
           "#.#.#.#.#.#.#.#.#",
           "#...............#",
           "#################",
       }},
      {"Slalom",
       {
           "###################",
           "#S................#",
           "#.................#",
           "#############...C.#",
           "#.................#",
           "#.C...#############",
           "#.................#",
           "#...............C.#",
           "###################",
       }},
      {"Ring Road",
       {
           "###############",
           "#S............#",
           "#.###########.#",
           "#.#....C....#.#",
           "#.#.#######.#.#",
           "#.#.#..C..#.#.#",
           "#...#.###.#...#",
           "#.#.#.....#.#.#",
           "#.#.###.###.#.#",
           "#.#....C....#.#",
           "#.####.######.#",
           "#......C......#",
           "###############",
       }},
  };
  return levels;
}

}  // namespace

GameSetup makeFreeplaySetup(const GameMap& map) {
  GameSetup setup;
  setup.map = map;
  // Bigger maps ask for a higher score.
  setup.rules.goalScore = std::clamp(map.count(Cell::Floor) / 8, 15, 60);
  return setup;
}

GameSetup makeCompSetup(int width, int height, bool upperLeft, bool isBot) {
  GameSetup setup;
  setup.map = GameMap::diagonalHalf(width, height, upperLeft);

  GameRules& rules = setup.rules;
  rules.boosters = false;
  rules.xpOrbs = false;
  rules.corruptedBlocks = false;
  rules.mapEvents = false;
  rules.specialMoves = false;
  rules.rewardChoice = true;
  rules.goalScore = 15;
  rules.moveInterval = isBot ? 0.19f : 0.15f;
  return setup;
}

int parkourLevelCount() {
  return static_cast<int>(parkourLevels().size());
}

const char* parkourLevelName(int level) {
  return parkourLevels()[level].name;
}

GameSetup makeParkourSetup(int level) {
  const std::vector<std::string>& rows = parkourLevels()[level].rows;
  const int height = static_cast<int>(rows.size());
  const int width = static_cast<int>(rows[0].size());

  GameSetup setup;
  setup.map = GameMap(width, height, Cell::Void);
  setup.hasFixedStart = true;

  // Turn the level's text picture into map cells, the start and the coins.
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      const Vec2i cell = {x, y};
      switch (rows[y][x]) {
        case '#': setup.map.set(cell, Cell::Wall); break;
        case '.': setup.map.set(cell, Cell::Floor); break;
        case 'S':
          setup.map.set(cell, Cell::Floor);
          setup.start = cell;
          break;
        case 'C':
          setup.map.set(cell, Cell::Floor);
          setup.fixedCoins.push_back(cell);
          break;
        default: break;  // Stays empty.
      }
    }
  }

  GameRules& rules = setup.rules;
  rules.boosters = false;
  rules.chanceApples = false;
  rules.xpOrbs = false;
  rules.corruptedBlocks = false;
  rules.mapEvents = false;
  rules.specialMoves = false;
  rules.finiteCoins = true;
  rules.moveInterval = 0.12f;
  return setup;
}
