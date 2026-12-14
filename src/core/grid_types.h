// grid_types.h
// Small value types shared by every module: grid positions and directions.
// The map, the snake and the items all live on a grid of cells, so almost
// every other file includes this one.

// `#pragma once` makes the compiler read this header only once per .cpp file,
// even when several other headers include it.
#pragma once

#include <cstdlib>  // std::abs

// A cell position (or an offset) on the grid. x grows to the right and
// y grows downwards, so {0, 0} is the top-left cell.
struct Vec2i {
  int x = 0;
  int y = 0;
};

// Operator overloads: they let us write `a == b` or `a + b` with two Vec2i
// values, just like with numbers.
// `inline` allows a function to be written in a header that many .cpp files
// include, without the linker complaining that it exists more than once.
inline bool operator==(Vec2i a, Vec2i b) { return a.x == b.x && a.y == b.y; }
inline bool operator!=(Vec2i a, Vec2i b) { return !(a == b); }
inline Vec2i operator+(Vec2i a, Vec2i b) { return {a.x + b.x, a.y + b.y}; }
inline Vec2i operator-(Vec2i a, Vec2i b) { return {a.x - b.x, a.y - b.y}; }

// Number of grid steps between two cells when moving only up/down/left/right.
// Used for "how far apart are these two cells" checks (magnet, portals).
inline int manhattanDistance(Vec2i a, Vec2i b) {
  return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

// The four ways the snake can face. An `enum class` is a type with a fixed
// list of named values; they must be written with the type name in front
// (Direction::Up) and do not silently turn into numbers.
enum class Direction { Up, Down, Left, Right };

// All four directions, handy for "for each neighbour" loops.
// `constexpr` means the value is fixed when the program is compiled.
inline constexpr Direction kAllDirections[4] = {
    Direction::Up, Direction::Down, Direction::Left, Direction::Right};

// The one-cell step that a direction represents. Up is {0, -1} because y
// grows downwards.
inline Vec2i toVector(Direction direction) {
  switch (direction) {
    case Direction::Up:    return {0, -1};
    case Direction::Down:  return {0, 1};
    case Direction::Left:  return {-1, 0};
    case Direction::Right: return {1, 0};
  }
  // Never reached: the switch covers every direction. It only stops the
  // compiler from warning about a missing return.
  return {0, 0};
}

// The direction pointing the other way. Used to stop the snake from turning
// back onto itself, and for the reversed controls of the Crooked Dealer.
inline Direction opposite(Direction direction) {
  switch (direction) {
    case Direction::Up:    return Direction::Down;
    case Direction::Down:  return Direction::Up;
    case Direction::Left:  return Direction::Right;
    case Direction::Right: return Direction::Left;
  }
  return direction;  // Never reached, see toVector().
}
