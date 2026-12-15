// game_map.cpp
// The map functions declared in game_map.h: building preset shapes, reading
// and writing cells, and the checks that keep a map playable (is all the
// floor connected, which cells are dead ends).
#include "core/game_map.h"

#include <cmath>  // std::fabs
#include <queue>  // std::queue

// Everything inside `namespace { }` can only be seen by this file. It is the
// place for small helpers that no other file needs.
namespace {

// Decides whether a cell belongs to a preset shape. nx and ny are the cell
// centre's coordinates scaled so the bounding box spans -1..1 on both axes,
// which makes the same formula work for every map size.
// <AI assisted>
bool shapeContains(MapShape shape, float nx, float ny) {
  // Distance from the middle along each axis (fabs = absolute value).
  const float ax = std::fabs(nx);
  const float ay = std::fabs(ny);
  switch (shape) {
    // Every cell of the box.
    case MapShape::Rectangle: return true;
    // Inside the circle of radius 1 (a circle becomes an ellipse when the
    // box is not square).
    case MapShape::Ellipse:   return nx * nx + ny * ny <= 1.0f;
    // The tiny extra on top of 1 keeps cells that sit exactly on the edge,
    // even when the float maths is a hair off.
    case MapShape::Diamond:   return ax + ay <= 1.0001f;
    // A vertical bar or a horizontal bar through the middle.
    case MapShape::Cross:     return ax <= 0.45f || ay <= 0.45f;
    // Everything except a block cut out of the middle.
    case MapShape::Ring:      return !(ax <= 0.35f && ay <= 0.35f);
    // Count is not a real shape.
    case MapShape::Count:     break;
  }
  return false;
}

}  // namespace

// The shape's name as text, used when the playtest tool prints its report.
// Count is not a preset shape, so it gets the name "Custom".
const char* shapeName(MapShape shape) {
  switch (shape) {
    case MapShape::Rectangle: return "Rectangle";
    case MapShape::Ellipse:   return "Ellipse";
    case MapShape::Diamond:   return "Diamond";
    case MapShape::Cross:     return "Cross";
    case MapShape::Ring:      return "Ring";
    case MapShape::Count:     break;
  }
  return "Custom";
}

// Creates a width x height map with every cell set to `fill`.
// The part after the `:` is a member initializer list: it gives the member
// variables their starting values. cells_ becomes a list of width * height
// copies of `fill`.
GameMap::GameMap(int width, int height, Cell fill)
    : width_(width), height_(height), cells_(width * height, fill) {}

// Builds one of the preset shapes used by the map maker.
// <AI assisted>
GameMap GameMap::fromShape(MapShape shape, int width, int height) {
  // Start with nothing but Void, then turn the cells inside the shape into Floor.
  GameMap map(width, height, Cell::Void);
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      // x + 0.5 is the centre of the cell. Dividing by the width gives 0..1,
      // and "* 2 - 1" stretches that to -1..1 as shapeContains() expects.
      const float nx = (x + 0.5f) / width * 2.0f - 1.0f;
      const float ny = (y + 0.5f) / height * 2.0f - 1.0f;
      if (shapeContains(shape, nx, ny)) map.set({x, y}, Cell::Floor);
    }
  }
  return map;
}

// True when the cell lies inside the grid. Checked before every access to
// cells_ so we never read or write outside the list.
bool GameMap::inBounds(Vec2i cell) const {
  return cell.x >= 0 && cell.x < width_ && cell.y >= 0 && cell.y < height_;
}

// Reads one cell. Anything outside the grid counts as Void, so callers do
// not need their own edge-of-map checks.
Cell GameMap::at(Vec2i cell) const {
  if (inBounds(cell)) {
    return cells_[indexOf(cell)];
  }
  return Cell::Void;
}

// Changes one cell. Cells outside the grid are silently ignored.
void GameMap::set(Vec2i cell, Cell value) {
  if (inBounds(cell)) cells_[indexOf(cell)] = value;
}

// Counts the cells that have the given value (for example all the Floor).
int GameMap::count(Cell value) const {
  int total = 0;
  // Range-based for: `cell` takes the value of each entry of cells_ in turn.
  for (Cell cell : cells_) {
    if (cell == value) total++;
  }
  return total;
}

// Counts the floor cells that can be reached from `start` by walking over
// floor. isFloorConnected uses it to check that a map is in one piece.
int GameMap::reachableFloorCount(Vec2i start) const {
  if (!isWalkable(start)) return 0;

  // Breadth-first flood fill over floor cells. `visited` remembers which
  // cells were already found, so each one is counted once. `frontier` is the
  // waiting list of found cells whose neighbours still need checking; a
  // std::queue hands them back in the order they were added.
  std::vector<bool> visited(cells_.size(), false);
  std::queue<Vec2i> frontier;
  visited[indexOf(start)] = true;
  frontier.push(start);
  int reached = 0;

  while (!frontier.empty()) {
    // Take the next waiting cell and count it.
    const Vec2i cell = frontier.front();
    frontier.pop();
    reached++;

    // Add its four neighbours to the waiting list, if they are floor and new.
    for (Direction direction : allDirections) {
      const Vec2i next = cell + toVector(direction);
      if (isWalkable(next) && !visited[indexOf(next)]) {
        visited[indexOf(next)] = true;
        frontier.push(next);
      }
    }
  }
  return reached;
}

// True when every floor cell can be reached from every other one. The map
// maker only accepts such maps, otherwise coins could appear out of reach.
bool GameMap::isFloorConnected() const {
  const int floorCells = count(Cell::Floor);
  if (floorCells == 0) return false;

  // Flood fill from the first floor cell; it must reach every other one.
  for (int y = 0; y < height_; y++) {
    for (int x = 0; x < width_; x++) {
      if (isWalkable({x, y})) return reachableFloorCount({x, y}) == floorCells;
    }
  }
  return false;  // Never reached: there is at least one floor cell.
}

// Finds the floor cells that lie in a dead end. The Game avoids putting
// items there, because a snake that goes in cannot turn around.
std::vector<bool> GameMap::deadEndCells() const {
  // Start with all floor "open", then keep closing cells that have fewer
  // than two open neighbours. Closing a tip can turn the cell before it into
  // a new tip, so repeat until a full pass changes nothing.
  std::vector<bool> open(cells_.size(), false);
  for (int y = 0; y < height_; y++) {
    for (int x = 0; x < width_; x++) open[indexOf({x, y})] = isWalkable({x, y});
  }

  bool changed = true;
  while (changed) {
    changed = false;
    for (int y = 0; y < height_; y++) {
      for (int x = 0; x < width_; x++) {
        const Vec2i cell = {x, y};
        if (!open[indexOf(cell)]) continue;  // Not floor, or already closed.

        // Count the neighbours that are still open.
        int openNeighbours = 0;
        for (Direction direction : allDirections) {
          const Vec2i next = cell + toVector(direction);
          if (inBounds(next) && open[indexOf(next)]) openNeighbours++;
        }

        // With fewer than two ways out, the only way to leave is the way
        // the snake came in: close the cell.
        if (openNeighbours < 2) {
          open[indexOf(cell)] = false;
          changed = true;
        }
      }
    }
  }

  // A dead end is floor that did not stay open.
  std::vector<bool> deadEnd(cells_.size(), false);
  for (int y = 0; y < height_; y++) {
    for (int x = 0; x < width_; x++) {
      const Vec2i cell = {x, y};
      deadEnd[indexOf(cell)] = isWalkable(cell) && !open[indexOf(cell)];
    }
  }
  return deadEnd;
}

// Two maps are equal when they have the same size and the same cells.
// `==` on two vectors compares them entry by entry.
bool GameMap::operator==(const GameMap& other) const {
  return width_ == other.width_ && height_ == other.height_ && cells_ == other.cells_;
}
