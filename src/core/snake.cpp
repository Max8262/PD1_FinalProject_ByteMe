#include "core/snake.h"

#include <algorithm>

void Snake::reset(Vec2i position, Direction direction, int length) {
  body_.assign(std::max(1, length), position);
  setDirection(direction);
}

void Snake::setDirection(Direction direction) {
  direction_ = direction;
  queuedTurns_.clear();
}

void Snake::queueTurn(Direction direction) {
  if (static_cast<int>(queuedTurns_.size()) >= kMaxQueuedTurns) return;

  // Compare against the heading the snake will have when this turn is used.
  const Direction heading = queuedTurns_.empty() ? direction_ : queuedTurns_.back();
  if (direction == heading || direction == opposite(heading)) return;

  queuedTurns_.push_back(direction);
}

void Snake::applyQueuedTurn() {
  if (queuedTurns_.empty()) return;
  direction_ = queuedTurns_.front();
  queuedTurns_.pop_front();
}

void Snake::advanceTo(Vec2i newHead) {
  body_.push_front(newHead);
  body_.pop_back();
}

void Snake::moveHeadTo(Vec2i position) {
  body_.front() = position;
}

void Snake::grow(int segments) {
  for (int i = 0; i < segments; i++) body_.push_back(body_.back());
}

int Snake::shrink(int segments, int minLength) {
  int removed = 0;
  while (removed < segments && length() > minLength) {
    body_.pop_back();
    removed++;
  }
  return removed;
}

void Snake::reverse() {
  // Find which way the tail end points: from the first segment that is not
  // stacked on the tail, towards the tail.
  Direction newDirection = opposite(direction_);
  const Vec2i tail = body_.back();
  for (int i = length() - 2; i >= 0; i--) {
    const Vec2i step = tail - body_[i];
    if (step == Vec2i{0, 0}) continue;  // Still stacked on the tail.
    for (Direction candidate : kAllDirections) {
      if (toVector(candidate) == step) newDirection = candidate;
    }
    break;
  }

  std::reverse(body_.begin(), body_.end());
  setDirection(newDirection);
}

bool Snake::occupies(Vec2i cell) const {
  return std::find(body_.begin(), body_.end(), cell) != body_.end();
}

bool Snake::headHitsBody() const {
  return std::find(body_.begin() + 1, body_.end(), head()) != body_.end();
}

void Snake::mapPositions(const std::function<Vec2i(Vec2i)>& relocate) {
  for (Vec2i& segment : body_) segment = relocate(segment);
}
