// playtest.cpp
// A bot that plays every game mode many times without a window, checks the
// game's rules after every frame, and prints a report:
//   - balance numbers per mode (wins, losses, how long games last),
//   - a coverage checklist proving that each mechanic really happened,
//   - any broken rule, with the seed needed to replay that exact game.
//
// Build and run:   make playtest              (5 games per setup)
// More games:      make playtest GAMES=20
// Other seeds:     build/playtest <games per setup> <first seed>
//
// Every game gets its own seed, counted up from the first one, so a run with
// the same two numbers replays exactly the same games.
//
// The program exits with 1 if a rule was broken or a mechanic never
// happened, so it can also be used as an automatic check.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "core/bot.h"
#include "core/comp_match.h"
#include "core/game.h"
#include "core/game_config.h"
#include "core/game_modes.h"
#include "core/random.h"

namespace {

const float kFrameTime = 1.0f / 60.0f;
const float kTimeLimit = 600.0f;           // Simulated seconds before a game is cut off.
const float kFreeplayTimeLimit = 3600.0f;  // Clearing the Debt takes much longer.
const int kMaxReportedProblems = 15;

// ===========================================================================
// The playtest bot
// ===========================================================================

// Plays like an eager human tester: grabs every item it can reach, sheds
// skin now and then, places a mix of bets, and (as a "daredevil") crashes on
// purpose while protected to check that the safety nets work.
class PlaytestBot {
 public:
  explicit PlaytestBot(bool daredevil) : daredevil_(daredevil) {
    options_.seekAllItems = true;
    options_.avoidDeadEnds = true;
  }

  // The direction key the bot presses this frame, if any.
  bool chooseKey(const Game& game, Direction& outKey) const {
    if (game.snake().hasQueuedTurn()) return false;  // Last key not used yet.
    if (daredevil_ && isCrashSafe(game)) return false;  // Let it hit something.

    outKey = chooseBotDirection(game, options_);
    // With reversed controls a player has to press the opposite key.
    if (game.effects().active(EffectType::ReverseControl)) outKey = opposite(outKey);
    return true;
  }

  // One frame of playing a Freeplay or Parkour game.
  void play(Game& game) const {
    // The bet menu: the mix of bets the design doc assumes
    // (60% Safe, 30% High Roller, 10% All-In).
    if (game.status() == GameStatus::AwaitingBet) {
      const int roll = randomInt(1, 100);
      game.placeBet(roll <= 60 ? BetTier::Safe : roll <= 90 ? BetTier::HighRoller : BetTier::AllIn);
      return;
    }

    Direction key;
    if (chooseKey(game, key)) game.steer(key);

    // Shed Skin is pressed at random moments.
    if (randomChance(0.01f)) game.triggerMolt();
  }

 private:
  // True while a crash cannot end the game (with a second to spare).
  static bool isCrashSafe(const Game& game) {
    const EffectTimers& effects = game.effects();
    return effects.remaining(EffectType::Protection) > 1.0f ||
           effects.remaining(EffectType::Invincible) > 1.0f;
  }

  BotOptions options_;
  bool daredevil_;
};

// ===========================================================================
// Rule checks
// ===========================================================================

// Returns what is wrong with the game's state, or an empty string.
std::string findBrokenRule(const Game& game) {
  if (game.status() == GameStatus::Lost) return "";  // A dead snake may overlap things.

  const GameMap& map = game.map();
  const Snake& snake = game.snake();

  for (Vec2i segment : snake.body()) {
    if (!map.isWalkable(segment)) return "a snake segment is not on floor";
  }
  if (snake.length() < config::kMinSnakeLength) return "the snake is shorter than allowed";
  if (map.reachableFloorCount(snake.head()) != map.count(Cell::Floor)) {
    return "part of the floor cannot be reached";
  }
  if (game.score() < 0) return "the score is negative";

  std::map<int, int> portalsPerLink;
  const std::vector<Item>& items = game.items();
  for (size_t i = 0; i < items.size(); i++) {
    if (!map.isWalkable(items[i].position)) return "an item is not on floor";
    if (snake.occupies(items[i].position)) return "an item lies under the snake";
    for (size_t j = i + 1; j < items.size(); j++) {
      if (items[i].position == items[j].position) return "two items share a cell";
    }
    if (items[i].type == ItemType::Portal) portalsPerLink[items[i].linkId]++;
  }
  for (const auto& link : portalsPerLink) {
    if (link.second != 2) return "a portal has no partner";
  }
  return "";
}

// ===========================================================================
// Report bookkeeping
// ===========================================================================

struct Report {
  GameStats totals;                    // Every game of every mode, summed.
  std::map<std::string, int> deaths;   // Death cause -> how often.
  std::map<std::string, int> extras;   // Coverage items that are not in GameStats.
  std::vector<std::string> problems;
  int problemCount = 0;
  int gamesPlayed = 0;

  void addProblem(const std::string& where, unsigned int seed, const std::string& what) {
    problemCount++;
    if (static_cast<int>(problems.size()) < kMaxReportedProblems) {
      problems.push_back(where + " (seed " + std::to_string(seed) + "): " + what);
    }
  }

  void addGame(const Game& game) {
    gamesPlayed++;
    totals.accumulate(game.stats());
    if (game.status() == GameStatus::Lost) deaths[deathCauseName(game.stats().deathCause)]++;
  }
};

// Results of several games of one setup, for one line of a table.
struct Tally {
  int games = 0;
  int wins = 0;
  int losses = 0;
  int timeouts = 0;
  float seconds = 0.0f;
  int score = 0;
  int length = 0;

  void add(const Game& game) {
    games++;
    if (game.status() == GameStatus::Won) wins++;
    else if (game.status() == GameStatus::Lost) losses++;
    else timeouts++;
    seconds += game.elapsedSeconds();
    score += game.score();
    length += game.snake().length();
  }

  void print(const std::string& label) const {
    const float n = games > 0 ? static_cast<float>(games) : 1.0f;
    std::printf("  %-24s %5d %5d %6d %8d %9.1fs %9.1f %10.1f\n", label.c_str(), games, wins,
                losses, timeouts, seconds / n, score / n, length / n);
  }
};

void printTableHeader(const char* title) {
  std::printf("\n%s\n", title);
  std::printf("  %-24s %5s %5s %6s %8s %10s %9s %10s\n", "setup", "games", "wins", "losses",
              "timeouts", "avg time", "avg score", "avg length");
}

// ===========================================================================
// Playing games
// ===========================================================================

// Plays one single-player game to the end (or to the time limit).
// True until the game is won or lost (an open bet menu still counts as playing).
bool isStillPlaying(const Game& game) {
  return game.status() != GameStatus::Won && game.status() != GameStatus::Lost;
}

Game playSolo(const GameSetup& setup, unsigned int seed, const std::string& where,
              float timeLimit, Report& report) {
  seedRandom(seed);
  Game game(setup);
  const PlaytestBot bot(seed % 2 == 1);  // Every second game is a daredevil.
  bool reported = false;

  while (isStillPlaying(game) && game.elapsedSeconds() < timeLimit) {
    bot.play(game);
    game.update(kFrameTime);

    const std::string broken = findBrokenRule(game);
    if (!broken.empty() && !reported) {
      report.addProblem(where, seed, broken);
      reported = true;  // One report per game is enough.
    }
  }
  report.addGame(game);
  return game;
}

// The numbers the design doc (Thoughts/All-In Anaconda.md, section 2) expects
// from an average player, to compare the bot's runs against.
const float kTargetMedianMinutes = 22.1f;
const float kTargetCoinsPerSecond = 0.30f;
const float kTargetBetsPerRun = 44.0f;

// Value at a given fraction of a sorted list (0.5 = the median).
float percentile(std::vector<float> values, float fraction) {
  if (values.empty()) return 0.0f;
  std::sort(values.begin(), values.end());
  const size_t index = static_cast<size_t>(fraction * (values.size() - 1) + 0.5f);
  return values[index];
}

// Freeplay: clear the 1,000,000 Snake Dollar Debt.
void playFreeplay(int gamesPerSetup, unsigned int& seed, Report& report) {
  struct Table { MapShape shape; int width; int height; };
  const Table tables[] = {
      {MapShape::Rectangle, 10, 10}, {MapShape::Rectangle, 20, 20},
      {MapShape::Rectangle, 30, 18}, {MapShape::Ellipse, 20, 20},
      {MapShape::Diamond, 20, 20},   {MapShape::Cross, 20, 20},
      {MapShape::Ring, 20, 20}};

  std::vector<float> clearMinutes;  // One entry per game that cleared the Debt.
  float coinsPerSecond = 0.0f;
  float betsPerRun = 0.0f;
  int games = 0;

  printTableHeader("FREEPLAY  (clear the 1,000,000 Debt; cut off after 60 minutes)");
  for (const Table& table : tables) {
    const std::string label = std::string(shapeName(table.shape)) + " " +
                              std::to_string(table.width) + "x" + std::to_string(table.height);
    const GameSetup setup =
        makeFreeplaySetup(GameMap::fromShape(table.shape, table.width, table.height));
    Tally tally;
    for (int i = 0; i < gamesPerSetup; i++) {
      const Game game = playSolo(setup, seed++, "Freeplay " + label, kFreeplayTimeLimit, report);
      tally.add(game);

      const GameStats& stats = game.stats();
      games++;
      coinsPerSecond += stats.itemsCollected[static_cast<int>(ItemType::Coin)] /
                        std::max(1.0f, game.elapsedSeconds());
      for (int tier = 0; tier < kBetTierCount; tier++) {
        betsPerRun += stats.betsWon[tier] + stats.betsLost[tier];
      }
      if (game.status() == GameStatus::Won) {
        clearMinutes.push_back(game.elapsedSeconds() / 60.0f);
        report.extras["Freeplay: Debt cleared"]++;
      }
    }
    tally.print(label);
  }

  // How the bot's runs compare with the pacing the design doc aims for.
  std::printf("\nDEBT PACING  (bot vs. the design doc's average player)\n");
  std::printf("  %-34s %10s %10s\n", "", "bot", "design");
  std::printf("  %-34s %7.1f min %7.1f min\n", "Median time to clear the Debt",
              percentile(clearMinutes, 0.5f), kTargetMedianMinutes);
  std::printf("  %-34s %7.1f min %10s\n", "Fastest 10% of runs",
              percentile(clearMinutes, 0.1f), "15.6 min");
  std::printf("  %-34s %7.1f min %10s\n", "Slowest 10% of runs",
              percentile(clearMinutes, 0.9f), "30.3 min");
  std::printf("  %-34s %11.2f %10.2f\n", "Coins eaten per second",
              coinsPerSecond / std::max(1, games), kTargetCoinsPerSecond);
  std::printf("  %-34s %11.1f %10.1f\n", "Bets placed per run",
              betsPerRun / std::max(1, games), kTargetBetsPerRun);
}

void playParkour(int gamesPerSetup, unsigned int& seed, Report& report) {
  printTableHeader("PARKOUR");
  for (int level = 0; level < parkourLevelCount(); level++) {
    const std::string label = parkourLevelName(level);
    Tally tally;
    for (int i = 0; i < gamesPerSetup; i++) {
      const Game game = playSolo(makeParkourSetup(level), seed++, "Parkour " + label, kTimeLimit, report);
      tally.add(game);
      if (game.status() == GameStatus::Won) report.extras["Parkour won: " + label]++;
    }
    tally.print(label);
  }
}

// Nobody touches the keyboard. An unattended snake must crash and end the
// game; a game that keeps running forever would be a bug.
void playHandsOff(int gamesPerSetup, unsigned int& seed, Report& report) {
  std::vector<std::pair<std::string, GameSetup>> setups;
  setups.push_back({"Freeplay 20x20",
                    makeFreeplaySetup(GameMap::fromShape(MapShape::Rectangle, 20, 20))});
  for (int level = 0; level < parkourLevelCount(); level++) {
    setups.push_back({std::string("Parkour ") + parkourLevelName(level), makeParkourSetup(level)});
  }

  printTableHeader("HANDS-OFF  (no input at all: every game must end in a crash)");
  for (const auto& entry : setups) {
    Tally tally;
    for (int i = 0; i < gamesPerSetup; i++) {
      const unsigned int gameSeed = seed++;
      seedRandom(gameSeed);
      Game game(entry.second);
      while (isStillPlaying(game) && game.elapsedSeconds() < kTimeLimit) {
        game.update(kFrameTime);
      }
      if (game.status() != GameStatus::Lost) {
        report.addProblem("Hands-off " + entry.first, gameSeed, "an idle snake did not crash");
      }
      report.addGame(game);
      tally.add(game);
    }
    tally.print(entry.first);
  }
}

// Comp mode: the playtest bot takes the player's seat against the real bot.
void playComp(int gamesPerSetup, unsigned int& seed, Report& report) {
  const int sizes[] = {8, 12, 16, 20};
  const PlaytestBot bot(false);

  std::printf("\nCOMP MODE  (playtest bot in the player's seat)\n");
  std::printf("  %-10s %5s %11s %8s %8s %10s\n", "map", "games", "player wins", "bot wins",
              "timeouts", "avg time");

  for (int size : sizes) {
    int playerWins = 0;
    int botWins = 0;
    int timeouts = 0;
    float seconds = 0.0f;

    for (int i = 0; i < gamesPerSetup; i++) {
      const unsigned int gameSeed = seed++;
      const std::string where = "Comp " + std::to_string(size) + "x" + std::to_string(size);
      seedRandom(gameSeed);
      CompMatch match(size, size);
      float elapsed = 0.0f;
      bool reported = false;

      while (match.result() == CompResult::InProgress && elapsed < kTimeLimit) {
        if (match.playerMustChoose()) {
          const bool expand = randomChance(0.5f);
          match.choosePlayerReward(expand ? RewardChoice::ExpandMap : RewardChoice::Jackpot);
          report.extras[expand ? "Comp: player expanded the map"
                               : "Comp: player gambled for the jackpot"]++;
        }
        Direction key;
        if (bot.chooseKey(match.playerGame(), key)) match.steerPlayer(key);
        match.update(kFrameTime);
        elapsed += kFrameTime;

        std::string broken = findBrokenRule(match.playerGame());
        if (broken.empty()) broken = findBrokenRule(match.botGame());
        if (!broken.empty() && !reported) {
          report.addProblem(where, gameSeed, broken);
          reported = true;
        }
      }

      seconds += elapsed;
      report.addGame(match.playerGame());
      report.addGame(match.botGame());
      report.extras["Comp: jackpot won"] += match.jackpotsWon();
      report.extras["Comp: jackpot missed"] += match.jackpotsMissed();
      if (match.result() == CompResult::PlayerWon) {
        playerWins++;
        report.extras["Comp: player won"]++;
      } else if (match.result() == CompResult::BotWon) {
        botWins++;
        report.extras["Comp: bot won"]++;
      } else {
        timeouts++;
      }
    }
    std::printf("  %-10s %5d %11d %8d %8d %9.1fs\n",
                (std::to_string(size) + "x" + std::to_string(size)).c_str(), gamesPerSetup,
                playerWins, botWins, timeouts, seconds / gamesPerSetup);
  }
}

// ===========================================================================
// The coverage checklist
// ===========================================================================

// Prints one checklist line. Returns false if the mechanic never happened.
bool printCoverageLine(const std::string& mechanic, int count) {
  std::printf("  %-38s %8d  %s\n", mechanic.c_str(), count, count > 0 ? "ok" : "NEVER HAPPENED");
  return count > 0;
}

// Returns how many mechanics were never seen.
int printCoverage(const Report& report) {
  const GameStats& totals = report.totals;
  int missing = 0;
  auto check = [&missing](const std::string& mechanic, int count) {
    if (!printCoverageLine(mechanic, count)) missing++;
  };

  std::printf("\nCOVERAGE  (how often each mechanic happened, all games together)\n");
  for (int i = 0; i < kItemTypeCount; i++) {
    check(std::string("Picked up: ") + itemName(static_cast<ItemType>(i)),
          totals.itemsCollected[i]);
  }
  check("Magnet pulled an item in", totals.magnetAbsorbed);
  check("Portal trip", totals.portalTrips);
  check("VIP level up", totals.levelUps);
  check("Tarnished Chip prevented a death", totals.protectionRespawns);
  check("Invincible snake bumped a wall", totals.invincibleBumps);
  check("Bouncer appeared", totals.corruptedSpawned);
  check("Bouncer smashed", totals.corruptedSmashed);
  check("Shed Skin", totals.molts);
  for (int i = 0; i < kBetTierCount; i++) {
    const std::string tier = betTierName(static_cast<BetTier>(i));
    check(tier + " won", totals.betsWon[i]);
    check(tier + " lost (Bad Beat)", totals.betsLost[i]);
  }
  check("Comp: map expanded", totals.mapExpansions);

  const char* deathCauses[] = {
      deathCauseName(DeathCause::OffMap), deathCauseName(DeathCause::Wall),
      deathCauseName(DeathCause::CorruptedBlock), deathCauseName(DeathCause::OwnBody)};
  for (const char* cause : deathCauses) {
    const auto found = report.deaths.find(cause);
    check(std::string("Death: ") + cause, found == report.deaths.end() ? 0 : found->second);
  }

  // Mode results. Listed by name so a result that never happened still shows.
  std::vector<std::string> modeResults = {
      "Freeplay: Debt cleared",
      "Comp: player won",
      "Comp: bot won",
      "Comp: player expanded the map",
      "Comp: player gambled for the jackpot",
      "Comp: jackpot won",
      "Comp: jackpot missed"};
  for (int level = 0; level < parkourLevelCount(); level++) {
    modeResults.push_back(std::string("Parkour won: ") + parkourLevelName(level));
  }
  for (const std::string& name : modeResults) {
    const auto found = report.extras.find(name);
    check(name, found == report.extras.end() ? 0 : found->second);
  }
  return missing;
}

}  // namespace

int main(int argc, char** argv) {
  // Usage: playtest [games per setup] [first seed]
  const int gamesPerSetup = argc > 1 ? std::max(1, std::atoi(argv[1])) : 5;
  unsigned int seed = argc > 2 ? static_cast<unsigned int>(std::atoi(argv[2])) : 1;

  std::printf("All-In Anaconda playtest: %d games per setup, first seed %u\n", gamesPerSetup,
              seed);

  Report report;
  playFreeplay(gamesPerSetup, seed, report);
  playParkour(gamesPerSetup, seed, report);
  playHandsOff(gamesPerSetup, seed, report);
  playComp(gamesPerSetup, seed, report);

  const int missing = printCoverage(report);

  std::printf("\nRULE CHECKS  (run after every frame of every game)\n");
  if (report.problemCount == 0) {
    std::printf("  No broken rules in %d games.\n", report.gamesPlayed);
  } else {
    std::printf("  %d games broke a rule:\n", report.problemCount);
    for (const std::string& problem : report.problems) std::printf("  - %s\n", problem.c_str());
  }

  const bool passed = report.problemCount == 0 && missing == 0;
  std::printf("\nRESULT: %s\n", passed ? "PASS" : "FAIL");
  return passed ? 0 : 1;
}
