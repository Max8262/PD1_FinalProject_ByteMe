// snake.h
// The snake's body and heading. It knows nothing about maps or items;
// the Game class decides where it is allowed to go.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include <deque>

#include "core/grid_types.h"

class Snake {
 public:
  // Places the whole snake on one cell. The segments are stacked and unfold
  // as the snake moves, so no free line of cells is needed (used for the
  // start of a game and for respawns after a crash).
  void reset(Vec2i position, Direction direction, int length);

  // Simple getters. The `const` after the brackets promises that the
  // function does not change the snake.
  Vec2i head() const { return body_.front(); }

  // All segments, head first. Returned as `const std::deque<Vec2i>&`: a
  // reference to our own list (no copy is made) that the caller may only read.
  const std::deque<Vec2i>& body() const { return body_; }

  // size() returns an unsigned number; `static_cast<int>(...)` converts it
  // to a normal int so it can be compared with other ints safely.
  int length() const { return static_cast<int>(body_.size()); }
  Direction direction() const { return direction_; }

  // Changes heading immediately and forgets buffered turns.
  void setDirection(Direction direction);

  // Buffers a turn for a later step. Turns that would reverse the snake onto
  // itself, or repeat the current heading, are ignored.
  void queueTurn(Direction direction);
  bool hasQueuedTurn() const { return !queuedTurns_.empty(); }

  // Takes the next buffered turn (if any) as the new heading.
  void applyQueuedTurn();

  // The cell the head would enter on the next step.
  Vec2i nextHeadPosition() const { return head() + toVector(direction_); }

  // Moves one step: the head enters `newHead`, the tail lets go of its cell.
  void advanceTo(Vec2i newHead);

  // Moves only the head (coming out of a Back Door portal).
  void moveHeadTo(Vec2i position);

  // Adds segments at the tail. They are stacked on the tail cell.
  void grow(int segments);

  // Removes segments from the tail but never goes below `minLength`.
  // Returns how many were actually removed.
  int shrink(int segments, int minLength);

  // Double Cross / Head Inversion (PRD 2.3): the tail becomes the head and
  // the snake heads the way the old tail was pointing away from.
  void reverse();

  // True when any segment is on this cell.
  bool occupies(Vec2i cell) const;

  // True when the head is on the same cell as another segment.
  bool headHitsBody() const;

 private:
  // How many key presses can wait in line. Two lets a quick "up, then left"
  // both count, even when pressed within one step.
  static constexpr int kMaxQueuedTurns = 2;

  // std::deque is a list that is fast to change at both ends. That fits a
  // snake: every step adds a cell at the head and removes one at the tail.
  // Member variables end in `_` to tell them apart from local variables.
  std::deque<Vec2i> body_;                 // Head first, tail last.
  Direction direction_ = Direction::Right;
  std::deque<Direction> queuedTurns_;      // Oldest key press first.
};
