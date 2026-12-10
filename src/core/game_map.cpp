#include "core/game_map.h"

#include <algorithm>
#include <cmath>
#include <queue>

namespace {

// Decides whether a cell belongs to a preset shape. nx and ny are the cell
// centre's coordinates scaled so the bounding box spans -1..1 on both axes.
bool shapeContains(MapShape shape, float nx, float ny) {
  const float ax = std::fabs(nx);
  const float ay = std::fabs(ny);
  switch (shape) {
    case MapShape::Rectangle: return true;
    case MapShape::Ellipse:   return nx * nx + ny * ny <= 1.0f;
    case MapShape::Diamond:   return ax + ay <= 1.0001f;
    case MapShape::Cross:     return ax <= 0.45f || ay <= 0.45f;
    case MapShape::Ring:      return !(ax <= 0.35f && ay <= 0.35f);
    case MapShape::Count:     break;
  }
  return false;
}

}  // namespace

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

GameMap::GameMap(int width, int height, Cell fill)
    : width_(width), height_(height), cells_(width * height, fill) {}

GameMap GameMap::fromShape(MapShape shape, int width, int height) {
  GameMap map(width, height, Cell::Void);
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      const float nx = (x + 0.5f) / width * 2.0f - 1.0f;
      const float ny = (y + 0.5f) / height * 2.0f - 1.0f;
      if (shapeContains(shape, nx, ny)) map.set({x, y}, Cell::Floor);
    }
  }
  return map;
}

GameMap GameMap::diagonalHalf(int width, int height, bool upperLeft) {
  GameMap map(width, height, Cell::Void);
  // The diagonal runs from the top-right corner to the bottom-left corner.
  // A cell centre is above it when (x+0.5)/width + (y+0.5)/height < 1.
  // Multiplying by 2*width*height keeps the comparison in whole numbers.
  const int diagonal = 2 * width * height;
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      const int side = (2 * x + 1) * height + (2 * y + 1) * width;
      const bool inHalf = upperLeft ? side < diagonal : side > diagonal;
      if (inHalf) map.set({x, y}, Cell::Floor);
    }
  }
  return map;
}

bool GameMap::inBounds(Vec2i cell) const {
  return cell.x >= 0 && cell.x < width_ && cell.y >= 0 && cell.y < height_;
}

Cell GameMap::at(Vec2i cell) const {
  return inBounds(cell) ? cells_[indexOf(cell)] : Cell::Void;
}

void GameMap::set(Vec2i cell, Cell value) {
  if (inBounds(cell)) cells_[indexOf(cell)] = value;
}

int GameMap::count(Cell value) const {
  return static_cast<int>(std::count(cells_.begin(), cells_.end(), value));
}

int GameMap::reachableFloorCount(Vec2i start) const {
  if (!isWalkable(start)) return 0;

  // Breadth-first flood fill over floor cells.
  std::vector<bool> visited(cells_.size(), false);
  std::queue<Vec2i> frontier;
  visited[indexOf(start)] = true;
  frontier.push(start);
  int reached = 0;

  while (!frontier.empty()) {
    const Vec2i cell = frontier.front();
    frontier.pop();
    reached++;
    for (Direction direction : kAllDirections) {
      const Vec2i next = cell + toVector(direction);
      if (isWalkable(next) && !visited[indexOf(next)]) {
        visited[indexOf(next)] = true;
        frontier.push(next);
      }
    }
  }
  return reached;
}

bool GameMap::isFloorConnected() const {
  const int floorCells = count(Cell::Floor);
  if (floorCells == 0) return false;

  // Flood fill from the first floor cell; it must reach every other one.
  for (int y = 0; y < height_; y++) {
    for (int x = 0; x < width_; x++) {
      if (isWalkable({x, y})) return reachableFloorCount({x, y}) == floorCells;
    }
  }
  return false;
}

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
        if (!open[indexOf(cell)]) continue;

        int openNeighbours = 0;
        for (Direction direction : kAllDirections) {
          const Vec2i next = cell + toVector(direction);
          if (inBounds(next) && open[indexOf(next)]) openNeighbours++;
        }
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

Vec2i GameMap::rotatePoint(Vec2i cell, bool clockwise) const {
  if (clockwise) return {height_ - 1 - cell.y, cell.x};
  return {cell.y, width_ - 1 - cell.x};
}

GameMap GameMap::rotated(bool clockwise) const {
  GameMap result(height_, width_, Cell::Void);
  for (int y = 0; y < height_; y++) {
    for (int x = 0; x < width_; x++) {
      result.set(rotatePoint({x, y}, clockwise), at({x, y}));
    }
  }
  return result;
}

GameMap GameMap::expanded() const {
  GameMap result(width_ + 2, height_ + 2, Cell::Void);
  for (int y = 0; y < result.height(); y++) {
    for (int x = 0; x < result.width(); x++) {
      // (x, y) in the result corresponds to (x-1, y-1) in this map.
      const Vec2i source = {x - 1, y - 1};
      if (at(source) != Cell::Void) {
        result.set({x, y}, at(source));
        continue;
      }
      // An empty cell becomes floor when it touches floor (corners included).
      bool touchesFloor = false;
      for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
          if (isWalkable({source.x + dx, source.y + dy})) touchesFloor = true;
        }
      }
      if (touchesFloor) result.set({x, y}, Cell::Floor);
    }
  }
  return result;
}

GameMap GameMap::shrunk(const std::vector<Vec2i>& keep) const {
  GameMap result = *this;
  for (int y = 0; y < height_; y++) {
    for (int x = 0; x < width_; x++) {
      const Vec2i cell = {x, y};
      if (!isWalkable(cell)) continue;
      if (std::find(keep.begin(), keep.end(), cell) != keep.end()) continue;

      // Floor on the edge of the shape (next to empty space) is removed.
      for (Direction direction : kAllDirections) {
        if (at(cell + toVector(direction)) == Cell::Void) {
          result.set(cell, Cell::Void);
          break;
        }
      }
    }
  }
  return result;
}

bool GameMap::operator==(const GameMap& other) const {
  return width_ == other.width_ && height_ == other.height_ && cells_ == other.cells_;
}
