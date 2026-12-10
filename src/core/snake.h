// snake.h
// The snake's body and heading. It knows nothing about maps or items;
// the Game class decides where it is allowed to go.
#pragma once

#include <deque>
#include <functional>

#include "core/grid_types.h"

class Snake {
 public:
  // Places the whole snake on one cell. The segments are stacked and unfold
  // as the snake moves, so no free line of cells is needed (used for the
  // start of a game and for Protection respawns).
  void reset(Vec2i position, Direction direction, int length);

  Vec2i head() const { return body_.front(); }
  const std::deque<Vec2i>& body() const { return body_; }  // Head first.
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

  // Moves only the head (portal exit).
  void moveHeadTo(Vec2i position);

  // Adds segments at the tail. They are stacked on the tail cell.
  void grow(int segments);

  // Removes segments from the tail but never goes below `minLength`.
  // Returns how many were actually removed.
  int shrink(int segments, int minLength);

  // Head Inversion (PRD 2.3): the tail becomes the head and the snake heads
  // the way the old tail was pointing away from.
  void reverse();

  bool occupies(Vec2i cell) const;
  bool headHitsBody() const;

  // Moves every segment through `relocate` (map rotation / scaling).
  void mapPositions(const std::function<Vec2i(Vec2i)>& relocate);

 private:
  static constexpr int kMaxQueuedTurns = 2;

  std::deque<Vec2i> body_;
  Direction direction_ = Direction::Right;
  std::deque<Direction> queuedTurns_;
};
