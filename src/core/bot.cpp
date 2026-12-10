#include "core/bot.h"

#include <queue>
#include <vector>

namespace {

bool isFood(ItemType type) {
  return type == ItemType::Coin || type == ItemType::AppleLowRisk ||
         type == ItemType::AppleHighRisk;
}

// Everything the bot needs to know about the board for one decision.
class BotView {
 public:
  BotView(const Game& game, const BotOptions& options)
      : map_(game.map()),
        snake_(game.snake()),
        canSmashBlocks_(game.effects().active(EffectType::MineImmunity)),
        isTarget_(map_.width() * map_.height(), false) {
    for (const Item& item : game.items()) {
      if (options.seekAllItems || isFood(item.type)) isTarget_[indexOf(item.position)] = true;
    }
    // While immune, a playtesting bot also goes and smashes corrupted blocks.
    if (options.seekAllItems && canSmashBlocks_) {
      for (int y = 0; y < map_.height(); y++) {
        for (int x = 0; x < map_.width(); x++) {
          if (map_.at({x, y}) == Cell::Corrupted) isTarget_[indexOf({x, y})] = true;
        }
      }
    }
  }

  int cellCount() const { return map_.width() * map_.height(); }
  int indexOf(Vec2i cell) const { return cell.y * map_.width() + cell.x; }
  bool isTarget(Vec2i cell) const { return isTarget_[indexOf(cell)]; }

  // A cell the head can enter without dying.
  bool isSafe(Vec2i cell) const {
    const bool open = map_.isWalkable(cell) ||
                      (canSmashBlocks_ && map_.at(cell) == Cell::Corrupted);
    return open && !snake_.occupies(cell);
  }

  // How many safe cells can be reached from `start` (counting stops at
  // `limit`, which is all the caller needs to know).
  int openSpace(Vec2i start, int limit) const {
    std::vector<bool> visited(cellCount(), false);
    std::queue<Vec2i> frontier;
    visited[indexOf(start)] = true;
    frontier.push(start);
    int reached = 0;

    while (!frontier.empty() && reached < limit) {
      const Vec2i cell = frontier.front();
      frontier.pop();
      reached++;
      for (Direction direction : kAllDirections) {
        const Vec2i next = cell + toVector(direction);
        if (isSafe(next) && !visited[indexOf(next)]) {
          visited[indexOf(next)] = true;
          frontier.push(next);
        }
      }
    }
    return reached;
  }

 private:
  const GameMap& map_;
  const Snake& snake_;
  bool canSmashBlocks_;
  std::vector<bool> isTarget_;
};

}  // namespace

Direction chooseBotDirection(const Game& game, const BotOptions& options) {
  const BotView view(game, options);
  const Snake& snake = game.snake();

  // 1. The moves that do not kill the snake right away.
  std::vector<Direction> safeMoves;
  for (Direction direction : kAllDirections) {
    if (direction == opposite(snake.direction())) continue;  // Cannot reverse.
    if (view.isSafe(snake.head() + toVector(direction))) safeMoves.push_back(direction);
  }
  if (safeMoves.empty()) return snake.direction();  // Doomed either way.

  // 2. Breadth-first search outwards from the head. For every reached cell
  //    we remember which first move led there (-1 = not reached yet), so
  //    when a target is found we already know which way to turn.
  std::vector<int> firstMove(view.cellCount(), -1);
  std::queue<Vec2i> frontier;
  for (Direction direction : safeMoves) {
    const Vec2i cell = snake.head() + toVector(direction);
    firstMove[view.indexOf(cell)] = static_cast<int>(direction);
    frontier.push(cell);
  }

  int chosen = -1;
  while (!frontier.empty() && chosen < 0) {
    const Vec2i cell = frontier.front();
    frontier.pop();
    if (view.isTarget(cell)) {
      chosen = firstMove[view.indexOf(cell)];
      break;
    }
    for (Direction direction : kAllDirections) {
      const Vec2i next = cell + toVector(direction);
      if (view.isSafe(next) && firstMove[view.indexOf(next)] < 0) {
        firstMove[view.indexOf(next)] = firstMove[view.indexOf(cell)];
        frontier.push(next);
      }
    }
  }

  // 3. Optional safety check: do not walk into a pocket the snake cannot
  //    fit in. If the chosen move is cramped (or there is no target), take
  //    the move with the most room instead.
  if (options.avoidDeadEnds) {
    const int needed = snake.length();
    auto roomAfter = [&](Direction direction) {
      return view.openSpace(snake.head() + toVector(direction), needed);
    };
    if (chosen < 0 || roomAfter(static_cast<Direction>(chosen)) < needed) {
      Direction roomiest = safeMoves.front();
      for (Direction direction : safeMoves) {
        if (roomAfter(direction) > roomAfter(roomiest)) roomiest = direction;
      }
      return roomiest;
    }
  }
  if (chosen >= 0) return static_cast<Direction>(chosen);

  // 4. Nothing to chase: keep going straight if possible.
  for (Direction direction : safeMoves) {
    if (direction == snake.direction()) return direction;
  }
  return safeMoves.front();
}
