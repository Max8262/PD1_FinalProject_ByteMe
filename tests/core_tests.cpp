// core_tests.cpp
// Small automatic checks of the game-logic library. No window is needed: the
// tests call the game's functions directly and compare the results with what
// we expect. If every check holds the program prints "All core tests passed."
// Otherwise it prints each failed check and exits with 1.
// Build and run with:  make test
#include <cstdio>  // std::printf
#include <vector>

#include "core/bot.h"
#include "core/game.h"
#include "core/game_modes.h"
#include "core/random.h"

// How many checks have failed so far. `static` here means the name is only
// visible inside this file.
static int failures = 0;

// CHECK(condition) is a macro: before compiling, every CHECK(...) in this
// file is replaced by the code below with the condition pasted in. If the
// condition is false it prints where the check is and counts a failure, and
// the tests carry on.
// It is a macro and not a function because only a macro can know the file
// (__FILE__) and line (__LINE__) it was used on, and print the condition's
// own text (#condition turns it into a string).
// The backslashes continue the macro onto the next line. The `do { } while (0)`
// wrapper runs the code once and makes CHECK(x); behave like one statement.
#define CHECK(condition)                                                \
  do {                                                                  \
    if (!(condition)) {                                                 \
      std::printf("FAILED %s:%d  %s\n", __FILE__, __LINE__, #condition); \
      failures++;                                                       \
    }                                                                   \
  } while (0)

// Every preset shape must be one connected region at every allowed size.
// Otherwise the map maker could hand the player a map with unreachable parts.
static void testShapesAreConnected() {
  // MapShape is an enum, which a loop cannot count through directly. So we
  // count with an int and turn it back into a MapShape with static_cast.
  // MapShape::Count is the last entry, so its number is how many shapes exist.
  for (int shape = 0; shape < static_cast<int>(MapShape::Count); shape++) {
    for (int w = GameMap::kMinSize; w <= GameMap::kMaxSize; w++) {
      for (int h = GameMap::kMinSize; h <= GameMap::kMaxSize; h++) {
        CHECK(GameMap::fromShape(static_cast<MapShape>(shape), w, h).isFloorConnected());
      }
    }
  }
}

// Dead ends are the tips where a snake cannot turn around. The game must
// find them so it never places a coin there.
static void testDeadEnds() {
  // A 3x3 room with a corridor of two cells sticking out to the right.
  // The map starts as all Void (6 wide, 3 high) and we carve the floor out.
  GameMap map(6, 3, Cell::Void);
  for (int y = 0; y < 3; y++) {
    for (int x = 0; x < 3; x++) map.set({x, y}, Cell::Floor);
  }
  map.set({3, 1}, Cell::Floor);
  map.set({4, 1}, Cell::Floor);

  // deadEndCells() returns one true/false per cell, row by row, so the cell
  // at (x, y) is at index y * width + x. The width here is 6.
  const std::vector<bool> deadEnd = map.deadEndCells();
  CHECK(deadEnd[1 * 6 + 4]);   // The tip of the corridor.
  CHECK(deadEnd[1 * 6 + 3]);   // The cell leading to it.
  CHECK(!deadEnd[1 * 6 + 2]);  // The room itself is fine.
  CHECK(!deadEnd[0]);          // So is the room's top-left corner.
}

// The snake's own moves: starting, turning, stepping, growing, shrinking
// and reversing.
static void testSnake() {
  // A new snake of length 3 at (5,5), heading right.
  Snake snake;
  snake.reset({5, 5}, Direction::Right, 3);
  CHECK(snake.length() == 3);
  CHECK(snake.head() == snake.body().back());  // All segments start stacked.

  snake.queueTurn(Direction::Left);  // Reversal is ignored.
  CHECK(!snake.hasQueuedTurn());

  // Three steps to the right unfold the snake onto (6,5), (7,5), (8,5).
  // Vec2i{8, 5} is wrapped in extra parentheses because the macro would
  // otherwise read the comma inside the braces as separating two arguments.
  snake.advanceTo({6, 5});
  snake.advanceTo({7, 5});
  snake.advanceTo({8, 5});
  CHECK(!snake.headHitsBody());
  CHECK(snake.head() == (Vec2i{8, 5}));

  // Grow by 2, then ask to remove 10 with a minimum length of 2: only 3 can
  // go, and shrink() returns how many it really removed.
  snake.grow(2);
  CHECK(snake.length() == 5);
  CHECK(snake.shrink(10, 2) == 3);

  // Head inversion: the tail (7,5) leads and the snake heads left.
  snake.reverse();
  CHECK(snake.head() == (Vec2i{7, 5}));
  CHECK(snake.direction() == Direction::Left);
}

// Every Parkour level must be built sensibly: all floor connected, the start
// cell on floor, and at least one coin to collect.
static void testParkourLevels() {
  for (int level = 0; level < parkourLevelCount(); level++) {
    const GameSetup setup = makeParkourSetup(level);
    CHECK(setup.map.isFloorConnected());
    CHECK(setup.map.isWalkable(setup.start));
    CHECK(!setup.fixedCoins.empty());
  }
}

// The rules that must hold after every update, whatever happened.
// `const Game&` means we look at the caller's game without copying it and
// promise not to change it.
static void checkInvariants(const Game& game) {
  if (game.status() == GameStatus::Lost) return;  // A dead snake may overlap things.
  // Range-based for: `segment` is each part of the snake's body in turn.
  for (Vec2i segment : game.snake().body()) CHECK(game.map().isWalkable(segment));
  for (const Item& item : game.items()) CHECK(game.map().isWalkable(item.position));
  CHECK(game.snake().length() >= 2);
  // The snake must be able to walk to every floor cell.
  CHECK(game.map().reachableFloorCount(game.snake().head()) ==
        game.map().count(Cell::Floor));
}

// True until the game is won or lost (an open gambling screen still counts as playing).
static bool isStillPlaying(const Game& game) {
  return game.status() != GameStatus::Won && game.status() != GameStatus::Lost;
}

// The gambling maths in casino.h.
static void testCasinoMaths() {
  // coinWorth(banked, coinValue): the banked money decides the Debt tier
  // (+10% per 100,000) and coinValue is the round's multiplier.
  CHECK(coinWorth(0, 1.0f) == 800);        // Tier 0, x1.
  CHECK(coinWorth(0, 3.0f) == 2400);        // Tier 0, x3.
  CHECK(coinWorth(150000, 1.0f) == 880);   // Tier 1 is 10% more.
  CHECK(coinWorth(2000000, 1.0f) == coinWorth(950000, 1.0f));  // Never past the last tier.

  // The wheel has one green pocket, 18 red and 18 black.
  int green = 0;
  int red = 0;
  int black = 0;
  for (int pocket = 0; pocket < kWheelPockets; pocket++) {
    const PocketColor color = pocketColor(wheelNumber(pocket));
    if (color == PocketColor::Green) green++;
    if (color == PocketColor::Red) red++;
    if (color == PocketColor::Black) black++;
  }
  CHECK(green == 1);
  CHECK(red == 18);
  CHECK(black == 18);

  // Keeping banks exactly the round's money. A bet banks either nothing or
  // the money times the payout.
  CHECK(playRound(RoundChoice::Keep, 1000).banked == 1000);
  for (int i = 0; i < 200; i++) {
    const RoundResult result = playRound(RoundChoice::Red, 1000);
    if (result.won) {
      CHECK(result.banked == 2500);
      CHECK(pocketColor(result.number) == PocketColor::Red);
    } else {
      CHECK(result.banked == 0);
    }
  }
}

// Lets the bot play many Freeplay games with every mechanic switched on to
// shake out crashes and broken states. ("Fuzzing" means throwing lots of
// varied input at a program to see if anything breaks.)
static void fuzzFreeplay() {
  for (int round = 0; round < 60; round++) {
    // A different map each round: `%` (the remainder) cycles through the
    // shapes, widths 8..21 and heights 7..15.
    const MapShape shape = static_cast<MapShape>(round % static_cast<int>(MapShape::Count));
    const int width = 8 + round % 14;
    const int height = 7 + round % 9;
    GameSetup setup = makeFreeplaySetup(GameMap::fromShape(shape, width, height));
    Game game(setup);

    // Play up to 20000 frames (about 5.5 minutes of game time), or until the
    // game ends.
    for (int frame = 0; frame < 20000 && isStillPlaying(game); frame++) {
      // Ask the bot for a direction, unless a turn is already waiting.
      if (!game.snake().hasQueuedTurn()) game.steer(chooseBotDirection(game));
      // Answer the gambling screens, cycling through the choices.
      if (game.status() == GameStatus::AwaitingRoundChoice) {
        game.chooseRound(static_cast<RoundChoice>(frame % kRoundChoiceCount));
      }
      if (game.status() == GameStatus::AwaitingSlotChoice) {
        game.spinSlot(static_cast<SlotTarget>(frame % 2));
      }
      // Advance the game by one frame (1/60 of a second) and check the rules.
      game.update(1.0f / 60.0f);
      checkInvariants(game);
    }
  }
}

// Every Parkour level must be possible to finish: the bot has to win each
// one within 20000 frames.
static void testParkourIsWinnable() {
  for (int level = 0; level < parkourLevelCount(); level++) {
    Game game(makeParkourSetup(level));
    for (int frame = 0; frame < 20000 && game.status() == GameStatus::Running; frame++) {
      if (!game.snake().hasQueuedTurn()) game.steer(chooseBotDirection(game));
      game.update(1.0f / 60.0f);
    }
    CHECK(game.status() == GameStatus::Won);
  }
}

// Runs every test, then reports.
int main() {
  // A fixed seed makes the game's random numbers the same on every run, so
  // a failure can be repeated.
  seedRandom(12345);
  testShapesAreConnected();
  testDeadEnds();
  testSnake();
  testCasinoMaths();
  testParkourLevels();
  testParkourIsWinnable();
  fuzzFreeplay();

  // The return value is the program's exit code: 0 means success, and 1
  // tells `make` that the tests failed.
  if (failures == 0) std::printf("All core tests passed.\n");
  if (failures == 0) return 0;
  return 1;
}
