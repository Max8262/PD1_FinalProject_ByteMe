// snake.cpp
// The Snake functions declared in snake.h: moving, turning, growing,
// shrinking and reversing the list of body cells.
#include "core/snake.h"

#include <algorithm>  // std::max

// Puts the whole snake on one cell, facing `direction`.
void Snake::reset(Vec2i position, Direction direction, int length) {
  // assign(n, value) replaces the list with n copies of value. std::max
  // makes sure there is at least a head, even if length is 0 or negative.
  body_.assign(std::max(1, length), position);
  setDirection(direction);
}

// Turns the snake right now. Key presses still waiting were meant for the
// old heading, so they are thrown away.
void Snake::setDirection(Direction direction) {
  direction_ = direction;
  queuedTurns_.clear();
}

// Remembers a key press so it can be used on one of the next steps. Without
// the buffer, two quick presses inside one step would lose the first one.
void Snake::queueTurn(Direction direction) {
  // The buffer is full: ignore the key press.
  if (static_cast<int>(queuedTurns_.size()) >= maxQueuedTurns) return;

  // Compare against the heading the snake will have when this turn is used:
  // the last buffered turn, or the current heading if nothing is buffered.
  Direction heading = direction_;
  if (!queuedTurns_.empty()) heading = queuedTurns_.back();

  // Going the same way changes nothing, and turning straight back would run
  // the head into the neck.
  if (direction == heading || direction == opposite(heading)) return;

  queuedTurns_.push_back(direction);
}

// Called once per step: uses the oldest buffered turn as the new heading.
void Snake::applyQueuedTurn() {
  if (queuedTurns_.empty()) return;
  direction_ = queuedTurns_.front();
  queuedTurns_.pop_front();
}

// Moves the snake one step. Adding a new head and dropping the tail cell
// moves the whole body without touching the segments in between.
void Snake::advanceTo(Vec2i newHead) {
  body_.push_front(newHead);
  body_.pop_back();
}

// Moves just the head to another cell (the exit of a portal). The body
// follows on the next steps.
void Snake::moveHeadTo(Vec2i position) {
  body_.front() = position;
}

// Makes the snake longer. Each new segment is a copy of the tail cell, so
// it sits on top of the tail and unfolds as the snake moves on.
void Snake::grow(int segments) {
  for (int i = 0; i < segments; i++) body_.push_back(body_.back());
}

// Cuts segments off the tail and reports how many were really removed.
int Snake::shrink(int segments, int minLength) {
  int removed = 0;
  // Stop when enough are gone or the snake is as short as it may get.
  while (removed < segments && length() > minLength) {
    body_.pop_back();
    removed++;
  }
  return removed;
}

// Swaps head and tail (the Double Cross booster).
void Snake::reverse() {
  // Find which way the tail end points: from the first segment that is not
  // stacked on the tail, towards the tail. If the whole snake is stacked on
  // one cell there is no such segment, so fall back to simply turning around.
  Direction newDirection = opposite(direction_);
  const Vec2i tail = body_.back();

  // Walk from the segment next to the tail towards the head.
  for (int i = length() - 2; i >= 0; i--) {
    const Vec2i step = tail - body_[i];
    if (step == Vec2i{0, 0}) continue;  // Still stacked on the tail.

    // `step` is the offset from this segment to the tail: the way the tail
    // end points. Normally it is one cell in one direction. After a trip
    // through a Back Door the two cells can be far apart, so compare the
    // horizontal and vertical distance and go by the larger one.
    const int across = step.x;
    const int down = step.y;
    const bool mostlySideways = std::abs(across) >= std::abs(down);
    if (mostlySideways) {
      if (across > 0) newDirection = Direction::Right;
      else newDirection = Direction::Left;
    } else {
      if (down > 0) newDirection = Direction::Down;
      else newDirection = Direction::Up;
    }
    break;  // Only the first segment off the tail matters.
  }

  // Flip the order of the body: swap the two ends, then move inwards until
  // the two positions meet in the middle.
  int front = 0;
  int back = length() - 1;
  while (front < back) {
    const Vec2i saved = body_[front];
    body_[front] = body_[back];
    body_[back] = saved;
    front++;
    back--;
  }

  setDirection(newDirection);
}

// True when any part of the snake is on this cell. The Game uses it to keep
// new items off the snake.
bool Snake::occupies(Vec2i cell) const {
  // Range-based for: `segment` takes the value of each body cell in turn.
  for (Vec2i segment : body_) {
    if (segment == cell) return true;
  }
  return false;
}

// True when the head has run into the rest of the body.
bool Snake::headHitsBody() const {
  // Start at 1 so the head (index 0) is not compared with itself.
  for (int i = 1; i < length(); i++) {
    if (body_[i] == head()) return true;
  }
  return false;
}
