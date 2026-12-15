// bot.cpp
// How the test bot decides where to go (declared in bot.h). It looks at the
// board, searches for the nearest target with a breadth-first search, and
// returns the first step of the way there.
#include "core/bot.h"

#include <queue>
#include <vector>

// Everything inside `namespace { }` can only be seen by this file.
namespace {

// What a basic bot goes after: Snake Dollars, apples and Jackpot Apples.
bool isFood(ItemType type) {
  return type == ItemType::Coin || type == ItemType::Apple || type == ItemType::JackpotApple;
}

// Everything the bot needs to know about the board for one decision. It is
// built fresh every time the bot has to choose a direction.
class BotView {
 public:
  // Looks at the game and marks every cell the bot wants to reach.
  // The part after the `:` is a member initializer list: it gives the member
  // variables their starting values before the body runs. isTarget_ starts
  // as one `false` per map cell.
  // `const Game&` passes the game by reference (no copy is made) and
  // promises not to change it.
  BotView(const Game& game, const BotOptions& options)
      : map_(game.map()),
        snake_(game.snake()),
        isTarget_(map_.width() * map_.height(), false) {
    // Mark the cells of the items worth fetching. Range-based for: `item`
    // refers to each item on the map in turn.
    for (const Item& item : game.items()) {
      if (options.seekAllItems || isFood(item.type)) isTarget_[indexOf(item.position)] = true;
    }

  }

  // Number of cells in the map's bounding box (the size of per-cell lists).
  int cellCount() const { return map_.width() * map_.height(); }

  // Position of a cell in a per-cell list: rows are stored one after another.
  int indexOf(Vec2i cell) const { return cell.y * map_.width() + cell.x; }

  // True when the bot wants to reach this cell.
  bool isTarget(Vec2i cell) const { return isTarget_[indexOf(cell)]; }

  // A cell the head can enter without crashing: floor that the snake's body
  // is not on.
  bool isSafe(Vec2i cell) const {
    return map_.isWalkable(cell) && !snake_.occupies(cell);
  }

  // How many safe cells can be reached from `start` (counting stops at
  // `limit`, which is all the caller needs to know). Used to tell a roomy
  // area from a pocket the snake would get stuck in.
  int openSpace(Vec2i start, int limit) const {
    // Breadth-first flood fill, the same idea as
    // GameMap::reachableFloorCount(). `visited` marks cells already found;
    // `frontier` is the waiting list of cells whose neighbours still need
    // checking (a std::queue hands them back in the order they were added).
    std::vector<bool> visited(cellCount(), false);
    std::queue<Vec2i> frontier;
    visited[indexOf(start)] = true;
    frontier.push(start);
    int reached = 0;

    while (!frontier.empty() && reached < limit) {
      // Take the next waiting cell and count it.
      const Vec2i cell = frontier.front();
      frontier.pop();
      reached++;

      // Add its safe, not yet visited neighbours to the waiting list.
      for (Direction direction : allDirections) {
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
  // Member variables end in `_`. The two with `&` are references: they are
  // other names for the game's own map and snake, not copies.
  const GameMap& map_;
  const Snake& snake_;
  std::vector<bool> isTarget_;  // One entry per cell, row by row.
};

}  // namespace

// Chooses the bot's next move. See bot.h for what the options do.
Direction chooseBotDirection(const Game& game, const BotOptions& options) {
  const BotView view(game, options);
  const Snake& snake = game.snake();

  // 1. The moves that do not crash the snake right away.
  std::vector<Direction> safeMoves;
  for (Direction direction : allDirections) {
    if (direction == opposite(snake.direction())) continue;  // Cannot reverse.
    if (view.isSafe(snake.head() + toVector(direction))) safeMoves.push_back(direction);
  }
  if (safeMoves.empty()) return snake.direction();  // Every move crashes.

  // 2. Breadth-first search outwards from the head. For every reached cell
  //    we remember which first move led there (-1 = not reached yet), so
  //    when a target is found we already know which way to turn.
  //    The moves are stored as ints so that -1 can mean "none":
  //    `static_cast<int>(direction)` turns a Direction into its number.
  std::vector<int> firstMove(view.cellCount(), -1);
  std::queue<Vec2i> frontier;

  // Start the search from the cells next to the head.
  for (Direction direction : safeMoves) {
    const Vec2i cell = snake.head() + toVector(direction);
    firstMove[view.indexOf(cell)] = static_cast<int>(direction);
    frontier.push(cell);
  }

  // Cells come out of the queue nearest first, so the first target found
  // is the closest one.
  int chosen = -1;
  while (!frontier.empty() && chosen < 0) {
    const Vec2i cell = frontier.front();
    frontier.pop();
    if (view.isTarget(cell)) {
      chosen = firstMove[view.indexOf(cell)];
      break;
    }

    // Not a target: spread to its neighbours. They are reached through the
    // same first move as this cell.
    for (Direction direction : allDirections) {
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
    // The snake needs at least as many free cells as it is long.
    const int needed = snake.length();

    // How much room is there behind the chosen move? `static_cast<Direction>`
    // turns the stored number back into a Direction.
    int chosenRoom = 0;
    if (chosen >= 0) {
      const Vec2i cell = snake.head() + toVector(static_cast<Direction>(chosen));
      chosenRoom = view.openSpace(cell, needed);
    }

    // Not enough room: compare all safe moves and keep the roomiest.
    if (chosenRoom < needed) {
      Direction roomiest = safeMoves.front();
      int mostRoom = -1;
      for (Direction direction : safeMoves) {
        const int room = view.openSpace(snake.head() + toVector(direction), needed);
        if (room > mostRoom) {
          mostRoom = room;
          roomiest = direction;
        }
      }
      return roomiest;
    }
  }

  // A target was found (and passed the safety check): go towards it.
  if (chosen >= 0) return static_cast<Direction>(chosen);

  // 4. Nothing to chase: keep going straight if possible.
  for (Direction direction : safeMoves) {
    if (direction == snake.direction()) return direction;
  }
  return safeMoves.front();
}
