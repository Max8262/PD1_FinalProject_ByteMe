// grid_types.h
// Small value types shared by every module: grid positions and directions.
#pragma once

#include <cstdlib>

// A cell position (or an offset) on the grid. y grows downwards.
struct Vec2i {
  int x = 0;
  int y = 0;
};

inline bool operator==(Vec2i a, Vec2i b) { return a.x == b.x && a.y == b.y; }
inline bool operator!=(Vec2i a, Vec2i b) { return !(a == b); }
inline Vec2i operator+(Vec2i a, Vec2i b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2i operator-(Vec2i a, Vec2i b) { return {a.x - b.x, a.y - b.y}; }

// Number of grid steps between two cells when moving only up/down/left/right.
inline int manhattanDistance(Vec2i a, Vec2i b) {
  return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

enum class Direction { Up, Down, Left, Right };

// All four directions, handy for "for each neighbour" loops.
inline constexpr Direction kAllDirections[4] = {
    Direction::Up, Direction::Down, Direction::Left, Direction::Right};

// The one-cell step that a direction represents.
inline Vec2i toVector(Direction direction) {
  switch (direction) {
    case Direction::Up:    return {0, -1};
    case Direction::Down:  return {0, 1};
    case Direction::Left:  return {-1, 0};
    case Direction::Right: return {1, 0};
  }
  return {0, 0};
}

inline Direction opposite(Direction direction) {
  switch (direction) {
    case Direction::Up:    return Direction::Down;
    case Direction::Down:  return Direction::Up;
    case Direction::Left:  return Direction::Right;
    case Direction::Right: return Direction::Left;
  }
  return direction;
}

// Quarter turn as seen on screen (Up -> Right -> Down -> Left -> Up).
inline Direction rotateClockwise(Direction direction) {
  switch (direction) {
    case Direction::Up:    return Direction::Right;
    case Direction::Right: return Direction::Down;
    case Direction::Down:  return Direction::Left;
    case Direction::Left:  return Direction::Up;
  }
  return direction;
}

inline Direction rotateCounterClockwise(Direction direction) {
  return opposite(rotateClockwise(direction));
}
