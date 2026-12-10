// game_map.h
// The playfield: a 2D grid of cells that can have any shape (PRD section 1).
#pragma once

#include <vector>

#include "core/grid_types.h"

enum class Cell {
  Void,       // Outside the map. Deadly, drawn as empty space.
  Floor,      // Walkable.
  Wall,       // Permanent obstacle (used by Parkour levels).
  Corrupted,  // Obstacle that appears when the snake goes hungry (PRD 2.6).
};

// Preset shapes offered by the map maker and used by "Sudden Transformation".
enum class MapShape { Rectangle, Ellipse, Diamond, Cross, Ring, Count };

const char* shapeName(MapShape shape);

class GameMap {
 public:
  static constexpr int kMinSize = 5;
  static constexpr int kMaxSize = 40;

  GameMap() = default;
  GameMap(int width, int height, Cell fill);

  // Builds one of the preset shapes inside a width x height bounding box.
  static GameMap fromShape(MapShape shape, int width, int height);

  // Builds one triangular half of a width x height grid cut along the
  // diagonal (Comp mode, PRD 4.1). Only whole cells are kept.
  static GameMap diagonalHalf(int width, int height, bool upperLeft);

  int width() const { return width_; }
  int height() const { return height_; }
  Vec2i center() const { return {width_ / 2, height_ / 2}; }

  bool inBounds(Vec2i cell) const;
  Cell at(Vec2i cell) const;  // Out-of-bounds cells read as Void.
  void set(Vec2i cell, Cell value);
  bool isWalkable(Vec2i cell) const { return at(cell) == Cell::Floor; }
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

  // --- Dynamic map events (PRD 1.2). Each returns a new map. ---

  // Quarter turn. The result is height x width.
  GameMap rotated(bool clockwise) const;
  // Where a cell of this map ends up after rotated(clockwise).
  Vec2i rotatePoint(Vec2i cell, bool clockwise) const;

  // Grows the floor by one cell in every direction. The result is two cells
  // wider and taller, and every old cell moves by (+1, +1).
  GameMap expanded() const;

  // Removes the outer layer of floor. Cells listed in `keep` survive.
  GameMap shrunk(const std::vector<Vec2i>& keep) const;

  bool operator==(const GameMap& other) const;

 private:
  int indexOf(Vec2i cell) const { return cell.y * width_ + cell.x; }

  int width_ = 0;
  int height_ = 0;
  std::vector<Cell> cells_;  // Row by row, width_ * height_ entries.
};
