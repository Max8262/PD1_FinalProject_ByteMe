// game_modes.cpp
// The setup of each game mode declared in game_modes.h. Freeplay only needs
// the player's map; the Parkour levels are drawn here as text pictures and
// turned into maps.
#include "core/game_modes.h"

#include <string>
#include <vector>

#include "core/game_config.h"

// Everything inside `namespace { }` can only be seen by this file.
namespace {

// --- Parkour levels -------------------------------------------------------
// Legend:  '#' wall   '.' floor   'S' snake start   'C' coin   ' ' empty
// Corridors never dead-end: a snake cannot turn around in a one-wide lane.

// One level: its name and its picture, one string per row of the map.
// std::vector is a list that can have any length.
struct ParkourLevel {
  const char* name;
  std::vector<std::string> rows;
};

// Returns the list of all Parkour levels.
// `static` on a local variable means the list is built only once, the first
// time this function runs, and then kept for every later call. The function
// returns a `const ...&`: a read-only reference to that list, not a copy.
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

// Freeplay uses the default rules (everything switched on, see GameRules in
// game.h) on the map the player made.
GameSetup makeFreeplaySetup(const GameMap& map) {
  GameSetup setup;
  setup.map = map;
  setup.rules.goalScore = config::kDebt;  // Win back 1,000,000 Snake Dollars.
  return setup;
}

// How many Parkour levels exist, so the app can go back to the first level
// after the last one.
int parkourLevelCount() {
  // size() returns an unsigned number; `static_cast<int>(...)` converts it
  // to a normal int.
  return static_cast<int>(parkourLevels().size());
}

// The name of a level, shown in the title on screen. `level` must be a
// valid level number (0 to parkourLevelCount() - 1).
const char* parkourLevelName(int level) {
  return parkourLevels()[level].name;
}

// Builds the map, the start cell, the coins and the rules of one Parkour level.
GameSetup makeParkourSetup(int level) {
  // The picture of the level. All rows have the same length, so the first
  // row gives the width and the number of rows gives the height.
  const std::vector<std::string>& rows = parkourLevels()[level].rows;
  const int height = static_cast<int>(rows.size());
  const int width = static_cast<int>(rows[0].size());

  // Start from an empty (all Void) map of that size.
  GameSetup setup;
  setup.map = GameMap(width, height, Cell::Void);
  setup.hasFixedStart = true;

  // Turn the level's text picture into map cells, the start and the coins.
  // rows[y][x] is the character in row y, column x.
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      const Vec2i cell = {x, y};
      switch (rows[y][x]) {
        case '#': setup.map.set(cell, Cell::Wall); break;
        case '.': setup.map.set(cell, Cell::Floor); break;
        case 'S':
          // The start is also floor, and the snake begins here.
          setup.map.set(cell, Cell::Floor);
          setup.start = cell;
          break;
        case 'C':
          // A coin lies on floor; remember where to put it.
          setup.map.set(cell, Cell::Floor);
          setup.fixedCoins.push_back(cell);
          break;
        default: break;  // Stays empty.
      }
    }
  }

  // Parkour is plain snake on a fixed course: switch off everything from
  // the casino story and let the level's own coins decide the win.
  // `GameRules&` makes `rules` another name for setup.rules, so the lines
  // below change the setup itself.
  GameRules& rules = setup.rules;
  rules.casino = false;
  rules.boosters = false;
  rules.xpOrbs = false;
  rules.finiteCoins = true;     // Win by eating every coin; none are added.
  rules.applesOnMap = 0;        // No apples: the snake keeps its starting length.
  rules.moveInterval = 0.12f;   // Seconds per step: faster than Freeplay's 0.20.
  return setup;
}
