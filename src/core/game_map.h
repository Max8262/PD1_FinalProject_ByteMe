// game_map.h
// The playfield: a 2D grid of cells that can have any shape (PRD section 1).
// The Game class asks it what is on a cell; the map maker and the Parkour
// levels fill it in.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include <vector>

#include "core/grid_types.h"

// What one cell of the map is. `enum class` = a type with a fixed list of
// named values, written as Cell::Floor, Cell::Wall, ...
enum class Cell {
  Void,       // Outside the map. Deadly, drawn as empty space.
  Floor,      // Walkable.
  Wall,       // Permanent obstacle (used by Parkour levels).
};

// Preset shapes offered by the map maker. Count is not a shape: because it
// comes last, its number equals how many shapes there are.
enum class MapShape { Rectangle, Ellipse, Diamond, Cross, Ring, Count };

// The shape's name as text (used in the playtest report).
const char* shapeName(MapShape shape);

class GameMap {
 public:
  // Smallest and largest width/height the map maker allows.
  // `static constexpr` = one fixed value shared by all maps, known when the
  // program is compiled.
  static constexpr int kMinSize = 5;
  static constexpr int kMaxSize = 40;

  // An empty 0 x 0 map. `= default` asks the compiler to write this
  // constructor for us, using the starting values given at the bottom.
  GameMap() = default;

  // A width x height map with every cell set to `fill`.
  GameMap(int width, int height, Cell fill);

  // Builds one of the preset shapes inside a width x height bounding box.
  // `static` here means it is called as GameMap::fromShape(...), without
  // needing an existing map.
  static GameMap fromShape(MapShape shape, int width, int height);

  // Simple getters. The `const` after the brackets promises that the
  // function does not change the map.
  int width() const { return width_; }
  int height() const { return height_; }
  Vec2i center() const { return {width_ / 2, height_ / 2}; }

  // True when the cell lies inside the width x height rectangle.
  bool inBounds(Vec2i cell) const;

  // Reads one cell. Out-of-bounds cells read as Void.
  Cell at(Vec2i cell) const;

  // Changes one cell. Does nothing for a cell outside the map.
  void set(Vec2i cell, Cell value);

  // Only Floor can be entered by the snake or hold an item.
  bool isWalkable(Vec2i cell) const { return at(cell) == Cell::Floor; }

  // How many cells of the map have this value.
  int count(Cell value) const;

  // Number of Floor cells reachable from `start` by walking over Floor.
  int reachableFloorCount(Vec2i start) const;

  // True when the map has floor and all of it is one connected region.
  bool isFloorConnected() const;

  // Marks the floor cells that lie in a dead end: a one-cell tip or a
  // corridor leading only to one. A snake that enters cannot turn around,
  // so nothing worth fetching may be placed there. One entry per cell, row
  // by row (index = y * width + x).
  std::vector<bool> deadEndCells() const;

  // Lets two maps be compared with `==`: same size and same cells.
  // `const GameMap&` passes the other map by reference (no copy is made)
  // and promises not to change it.
  bool operator==(const GameMap& other) const;

 private:
  // Position of a cell in the cells_ list: rows are stored one after
  // another, so skip y full rows and then go x cells along.
  int indexOf(Vec2i cell) const { return cell.y * width_ + cell.x; }

  // Member variables end in `_` so they are easy to tell apart from local
  // variables and parameters.
  int width_ = 0;
  int height_ = 0;

  // std::vector is a list that can have any length. This one holds the
  // whole grid row by row, width_ * height_ entries.
  std::vector<Cell> cells_;
};
