// core_tests.cpp
// Headless checks for the game-logic library (no window needed).
// Build and run with:  make test
#include <cstdio>

#include "core/bot.h"
#include "core/comp_match.h"
#include "core/game.h"
#include "core/game_modes.h"
#include "core/random.h"

static int failures = 0;

#define CHECK(condition)                                                \
  do {                                                                  \
    if (!(condition)) {                                                 \
      std::printf("FAILED %s:%d  %s\n", __FILE__, __LINE__, #condition); \
      failures++;                                                       \
    }                                                                   \
  } while (0)

// Every preset shape must be one connected region at every allowed size.
static void testShapesAreConnected() {
  for (int shape = 0; shape < static_cast<int>(MapShape::Count); shape++) {
    for (int w = GameMap::kMinSize; w <= GameMap::kMaxSize; w++) {
      for (int h = GameMap::kMinSize; h <= GameMap::kMaxSize; h++) {
        CHECK(GameMap::fromShape(static_cast<MapShape>(shape), w, h).isFloorConnected());
      }
    }
  }
}

static void testDiagonalHalves() {
  for (int size = 5; size <= 30; size++) {
    const GameMap upper = GameMap::diagonalHalf(size, size + 3, true);
    const GameMap lower = GameMap::diagonalHalf(size, size + 3, false);
    CHECK(upper.isFloorConnected());
    CHECK(lower.isFloorConnected());
    // The halves mirror each other and never share a cell.
    CHECK(upper.count(Cell::Floor) == lower.count(Cell::Floor));
    for (int y = 0; y < upper.height(); y++) {
      for (int x = 0; x < upper.width(); x++) {
        CHECK(!(upper.isWalkable({x, y}) && lower.isWalkable({x, y})));
      }
    }
  }
}

static void testExpand() {
  const GameMap map = GameMap::fromShape(MapShape::Rectangle, 6, 6);
  const GameMap bigger = map.expanded();
  CHECK(bigger.width() == 8 && bigger.count(Cell::Floor) == 64);
}

// Dead ends are the tips where a snake cannot turn around.
static void testDeadEnds() {
  // A 3x3 room with a corridor of two cells sticking out to the right.
  GameMap map(6, 3, Cell::Void);
  for (int y = 0; y < 3; y++) {
    for (int x = 0; x < 3; x++) map.set({x, y}, Cell::Floor);
  }
  map.set({3, 1}, Cell::Floor);
  map.set({4, 1}, Cell::Floor);

  const std::vector<bool> deadEnd = map.deadEndCells();
  CHECK(deadEnd[1 * 6 + 4]);   // The tip of the corridor.
  CHECK(deadEnd[1 * 6 + 3]);   // The cell leading to it.
  CHECK(!deadEnd[1 * 6 + 2]);  // The room itself is fine.
  CHECK(!deadEnd[0]);

  // Both pointed ends of a Comp half are dead ends; its middle is not.
  const GameMap half = GameMap::diagonalHalf(8, 8, true);
  const std::vector<bool> halfDeadEnd = half.deadEndCells();
  CHECK(halfDeadEnd[0 * 8 + 6]);
  CHECK(halfDeadEnd[6 * 8 + 0]);
  CHECK(!halfDeadEnd[1 * 8 + 1]);
}

static void testSnake() {
  Snake snake;
  snake.reset({5, 5}, Direction::Right, 3);
  CHECK(snake.length() == 3);
  CHECK(snake.head() == snake.body().back());  // All segments start stacked.

  snake.queueTurn(Direction::Left);  // Reversal is ignored.
  CHECK(!snake.hasQueuedTurn());

  snake.advanceTo({6, 5});
  snake.advanceTo({7, 5});
  snake.advanceTo({8, 5});
  CHECK(!snake.headHitsBody());
  CHECK(snake.head() == (Vec2i{8, 5}));

  snake.grow(2);
  CHECK(snake.length() == 5);
  CHECK(snake.shrink(10, 2) == 3);

  // Head inversion: the tail (7,5) leads and the snake heads left.
  snake.reverse();
  CHECK(snake.head() == (Vec2i{7, 5}));
  CHECK(snake.direction() == Direction::Left);
}

static void testParkourLevels() {
  for (int level = 0; level < parkourLevelCount(); level++) {
    const GameSetup setup = makeParkourSetup(level);
    CHECK(setup.map.isFloorConnected());
    CHECK(setup.map.isWalkable(setup.start));
    CHECK(!setup.fixedCoins.empty());
  }
}

// The rules that must hold after every update, whatever happened.
static void checkInvariants(const Game& game) {
  if (game.status() == GameStatus::Lost) return;
  for (Vec2i segment : game.snake().body()) CHECK(game.map().isWalkable(segment));
  for (const Item& item : game.items()) CHECK(game.map().isWalkable(item.position));
  CHECK(game.snake().length() >= 2);
  CHECK(game.map().reachableFloorCount(game.snake().head()) ==
        game.map().count(Cell::Floor));
}

static bool isStillPlaying(const Game& game) {
  return game.status() != GameStatus::Won && game.status() != GameStatus::Lost;
}

// Coin worth and the Coin Value ladder, against the design doc's numbers.
static void testCasinoMaths() {
  CHECK(coinWorth(0, 0) == 500);         // Tier 0, x1.
  CHECK(coinWorth(0, 5) == 4000);        // Tier 0, x8.
  CHECK(coinWorth(150000, 0) == 550);    // Tier 1.
  CHECK(coinWorth(950000, 0) == 1179);   // Tier 9.
  CHECK(coinWorth(2000000, 0) == 1179);  // Never past the last tier.
  CHECK(betRungs(BetTier::AllIn) == 3);
  CHECK(betWinChance(BetTier::Safe, 1) > 0.549f && betWinChance(BetTier::Safe, 1) < 0.551f);
  CHECK(betWinChance(BetTier::Safe, 50) < 0.651f);  // The VIP bonus is capped.
}

// Lets the bot play many Freeplay games with every mechanic switched on to
// shake out crashes and broken states.
static void fuzzFreeplay() {
  for (int round = 0; round < 60; round++) {
    const MapShape shape = static_cast<MapShape>(round % static_cast<int>(MapShape::Count));
    GameSetup setup = makeFreeplaySetup(GameMap::fromShape(shape, 8 + round % 14, 7 + round % 9));
    Game game(setup);

    for (int frame = 0; frame < 20000 && isStillPlaying(game); frame++) {
      if (!game.snake().hasQueuedTurn()) game.steer(chooseBotDirection(game));
      if (frame % 700 == 0) game.triggerMolt();
      // Answer every bet menu, cycling through the three tiers.
      if (game.status() == GameStatus::AwaitingBet) {
        game.placeBet(static_cast<BetTier>(frame % kBetTierCount));
      }
      game.update(1.0f / 60.0f);
      checkInvariants(game);
    }
  }
}

static void fuzzComp() {
  int finished = 0;
  for (int round = 0; round < 30; round++) {
    CompMatch match(8 + round % 10, 8 + round % 7);
    for (int frame = 0; frame < 40000 && match.result() == CompResult::InProgress; frame++) {
      if (match.playerMustChoose()) {
        match.choosePlayerReward(frame % 2 == 0 ? RewardChoice::ExpandMap : RewardChoice::Jackpot);
      }
      // The bot's brain drives the player's snake as well.
      if (!match.playerGame().snake().hasQueuedTurn()) {
        match.steerPlayer(chooseBotDirection(match.playerGame()));
      }
      match.update(1.0f / 60.0f);
      checkInvariants(match.playerGame());
      checkInvariants(match.botGame());
    }
    if (match.result() != CompResult::InProgress) finished++;
  }
  CHECK(finished == 30);  // Every match must end with a winner.
}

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

int main() {
  seedRandom(12345);
  testShapesAreConnected();
  testDiagonalHalves();
  testExpand();
  testDeadEnds();
  testSnake();
  testCasinoMaths();
  testParkourLevels();
  testParkourIsWinnable();
  fuzzFreeplay();
  fuzzComp();

  if (failures == 0) std::printf("All core tests passed.\n");
  return failures == 0 ? 0 : 1;
}
