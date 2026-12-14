// playtest.cpp
// A bot that plays every game mode many times without a window, checks the
// game's rules after every frame, and prints a report:
//   - balance numbers per mode (wins, losses, how long games last),
//   - how fast the 1,000,000 Debt is cleared compared with the design doc,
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
#include <algorithm>  // std::sort, std::max
#include <cstdio>     // std::printf
#include <cstdlib>    // std::atoi
#include <map>
#include <string>
#include <utility>    // std::pair
#include <vector>

#include "core/auto_player.h"
#include "core/game.h"
#include "core/game_config.h"
#include "core/game_modes.h"
#include "core/random.h"

// Everything inside `namespace { }` can only be used in this file. That keeps
// these helper names from clashing with names in the game's own code.
namespace {

// The game is advanced in steps of 1/60 of a second, like a 60 FPS window.
const float kFrameTime = 1.0f / 60.0f;
const float kTimeLimit = 600.0f;           // Simulated seconds before a game is cut off.
const float kFreeplayTimeLimit = 3600.0f;  // Clearing the Debt takes much longer.
const float kHandsOffSeconds = 60.0f;      // Length of a game that nobody steers.
const int kMaxReportedProblems = 15;       // Keeps the report short if a lot goes wrong.

// ===========================================================================
// Rule checks
// ===========================================================================

// Looks at the game's state and returns a sentence describing the first rule
// it breaks, or an empty string if everything is fine. It is called after
// every frame, so a bug is caught at the moment it happens.
// `const Game&` means we look at the caller's game without copying it and
// promise not to change it.
std::string findBrokenRule(const Game& game) {
  if (game.status() == GameStatus::Lost) return "";  // A dead snake may overlap things.

  const GameMap& map = game.map();
  const Snake& snake = game.snake();

  // Every part of the snake must be on a floor cell.
  // (A range-based for: `segment` is each element of the body in turn.)
  for (Vec2i segment : snake.body()) {
    if (!map.isWalkable(segment)) return "a snake segment is not on floor";
  }
  if (snake.length() < config::kMinSnakeLength) return "the snake is shorter than allowed";

  // The snake must be able to walk to every floor cell, so no coin can ever
  // end up somewhere it cannot be fetched.
  if (map.reachableFloorCount(snake.head()) != map.count(Cell::Floor)) {
    return "part of the floor cannot be reached";
  }
  if (game.score() < 0) return "the score is negative";

  // Check every item. Portals come in pairs that share a link id, so we also
  // count how many portals each link id has.
  // (std::map<int, int> is a lookup table: link id -> number of portals.
  // A number that was never stored starts at 0.)
  std::map<int, int> portalsPerLink;
  const std::vector<Item>& items = game.items();
  for (size_t i = 0; i < items.size(); i++) {
    if (!map.isWalkable(items[i].position)) return "an item is not on floor";
    if (snake.occupies(items[i].position)) return "an item lies under the snake";
    // Compare with every later item, so each pair is checked once.
    for (size_t j = i + 1; j < items.size(); j++) {
      if (items[i].position == items[j].position) return "two items share a cell";
    }
    if (items[i].type == ItemType::Portal) portalsPerLink[items[i].linkId]++;
  }

  // Each entry of a map is a pair: `first` is the key (the link id) and
  // `second` is the value (how many portals have that id).
  for (const auto& link : portalsPerLink) {
    if (link.second != 2) return "a portal has no partner";
  }
  return "";
}

// ===========================================================================
// Report bookkeeping
// ===========================================================================

// Everything the final report needs, collected while the games are played.
struct Report {
  GameStats totals;                    // Every game of every mode, summed.
  std::map<std::string, int> deaths;   // Death cause -> how often.
  std::map<std::string, int> extras;   // Coverage items that are not in GameStats.
  std::vector<std::string> problems;   // A growing list of broken-rule messages.
  int problemCount = 0;
  int gamesPlayed = 0;

  // Records a broken rule. All of them are counted, but only the first few
  // are kept as text. `where` names the mode and map, `seed` replays the game.
  void addProblem(const std::string& where, unsigned int seed, const std::string& what) {
    problemCount++;
    // size() is an unsigned number; static_cast<int> turns it into an int so
    // it can be compared with an int without a compiler warning.
    if (static_cast<int>(problems.size()) < kMaxReportedProblems) {
      problems.push_back(where + " (seed " + std::to_string(seed) + "): " + what);
    }
  }

  // Adds a finished game's counters to the totals and notes how it died.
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
  int timeouts = 0;       // Games still going when the time limit was reached.
  float seconds = 0.0f;   // The three sums below are divided by `games` when printed.
  int score = 0;
  int length = 0;

  // Counts one finished game.
  void add(const Game& game) {
    games++;
    if (game.status() == GameStatus::Won) wins++;
    else if (game.status() == GameStatus::Lost) losses++;
    else timeouts++;
    seconds += game.elapsedSeconds();
    score += game.score();
    length += game.snake().length();
  }

  // Prints the table line: the counts, then the averages per game.
  void print(const std::string& label) const {
    // Divide by 1 if no games were played, to avoid dividing by zero.
    float n = 1.0f;
    if (games > 0) n = static_cast<float>(games);
    const float averageSeconds = seconds / n;
    const float averageScore = score / n;
    const float averageLength = length / n;

    // printf format codes: %-24s is text padded to 24 characters and aligned
    // left, %5d is a whole number 5 characters wide, and %9.1f is a decimal
    // number 9 characters wide with 1 digit after the point.
    // label.c_str() hands printf the std::string as the C text it expects.
    std::printf("  %-24s %5d %5d %6d %8d %9.1fs %9.1f %10.1f\n", label.c_str(), games, wins,
                losses, timeouts, averageSeconds, averageScore, averageLength);
  }
};

// Prints a table's title and column names. The widths match Tally::print.
void printTableHeader(const char* title) {
  std::printf("\n%s\n", title);
  std::printf("  %-24s %5s %5s %6s %8s %10s %9s %10s\n", "setup", "games", "wins", "losses",
              "timeouts", "avg time", "avg score", "avg length");
}

// ===========================================================================
// Playing games
// ===========================================================================

// True until the game is won or lost (an open gambling screen still counts as playing).
bool isStillPlaying(const Game& game) {
  return game.status() != GameStatus::Won && game.status() != GameStatus::Lost;
}

// Lets the bot play one game to the end (or to the time limit), checking the
// rules after every frame. Returns the finished game so the caller can read
// its results. `where` is only used to label a problem in the report.
// `Report& report` is a reference without const: the function writes into
// the caller's report.
Game playSolo(const GameSetup& setup, unsigned int seed, const std::string& where,
              float timeLimit, Report& report) {
  // Seeding first makes this game's random numbers the same on every run.
  seedRandom(seed);
  Game game(setup);
  const AutoPlayer bot(seed % 2 == 1);  // Every second game is a daredevil.
  bool reported = false;

  while (isStillPlaying(game) && game.elapsedSeconds() < timeLimit) {
    // One frame: the bot presses its keys, then the game moves on.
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
const float kTargetBetsPerRun = 10.0f;

// Value at a given fraction of a sorted list (0.5 = the median, 0.1 = the
// value that only a tenth of the list is below). `values` is passed without
// `&`, so this is a copy and sorting it does not disturb the caller's list.
float percentile(std::vector<float> values, float fraction) {
  if (values.empty()) return 0.0f;
  std::sort(values.begin(), values.end());
  // Position in the list, rounded to the nearest whole index (the + 0.5f).
  const size_t index = static_cast<size_t>(fraction * (values.size() - 1) + 0.5f);
  return values[index];
}

// Freeplay: clear the 1,000,000 Snake Dollar Debt. Plays every map in the
// list, prints one table line per map, then the Debt pacing section.
// `unsigned int& seed` is a reference, so adding 1 here advances the caller's
// counter and the next mode carries on with fresh seeds.
void playFreeplay(int gamesPerSetup, unsigned int& seed, Report& report) {
  // The maps to play on: a shape and its size.
  struct Table { MapShape shape; int width; int height; };
  const Table tables[] = {
      {MapShape::Rectangle, 10, 10}, {MapShape::Rectangle, 20, 20},
      {MapShape::Rectangle, 30, 18}, {MapShape::Ellipse, 20, 20},
      {MapShape::Diamond, 20, 20},   {MapShape::Cross, 20, 20},
      {MapShape::Ring, 20, 20}};

  // Sums over all Freeplay games, for the pacing section below.
  std::vector<float> clearMinutes;  // One entry per game that cleared the Debt.
  float coinsPerSecond = 0.0f;
  float betsPerRun = 0.0f;
  int games = 0;

  printTableHeader("FREEPLAY  (clear the 1,000,000 Debt; cut off after 60 minutes)");
  for (const Table& table : tables) {
    // Build the row label, for example "Rectangle 20x20", and the setup.
    const std::string label = std::string(shapeName(table.shape)) + " " +
                              std::to_string(table.width) + "x" + std::to_string(table.height);
    const GameSetup setup =
        makeFreeplaySetup(GameMap::fromShape(table.shape, table.width, table.height));
    Tally tally;
    for (int i = 0; i < gamesPerSetup; i++) {
      // Take the next seed for this game and move the counter on.
      const unsigned int gameSeed = seed;
      seed++;
      const Game game = playSolo(setup, gameSeed, "Freeplay " + label, kFreeplayTimeLimit, report);
      tally.add(game);

      // Coins per second for this game. std::max keeps us from dividing by
      // less than one second.
      const GameStats& stats = game.stats();
      games++;
      const int coinsEaten = stats.itemsCollected[static_cast<int>(ItemType::Coin)];
      coinsPerSecond += coinsEaten / std::max(1.0f, game.elapsedSeconds());

      // Count the rounds that were bet on the wheel. Choice 0 is Keep, so the
      // loop starts at 1 (Red, Black, Green). Every bet was won or lost.
      for (int choice = 1; choice < kRoundChoiceCount; choice++) {
        betsPerRun += stats.roundsWon[choice] + stats.roundsLost[choice];
      }
      if (game.status() == GameStatus::Won) {
        clearMinutes.push_back(game.elapsedSeconds() / 60.0f);
        report.extras["Freeplay: Debt cleared"]++;
      }
    }
    tally.print(label);
  }

  // How the bot's runs compare with the pacing the design doc aims for.
  // The sums are divided by the number of games (at least 1) to get averages.
  const int gamesOrOne = std::max(1, games);
  std::printf("\nDEBT PACING  (bot vs. the design doc's average player)\n");
  std::printf("  %-34s %10s %10s\n", "", "bot", "design");
  std::printf("  %-34s %7.1f min %7.1f min\n", "Median time to clear the Debt",
              percentile(clearMinutes, 0.5f), kTargetMedianMinutes);
  std::printf("  %-34s %7.1f min %10s\n", "Fastest 10% of runs",
              percentile(clearMinutes, 0.1f), "15.1 min");
  std::printf("  %-34s %7.1f min %10s\n", "Slowest 10% of runs",
              percentile(clearMinutes, 0.9f), "31.5 min");
  std::printf("  %-34s %11.2f %10.2f\n", "Coins eaten per second",
              coinsPerSecond / gamesOrOne, kTargetCoinsPerSecond);
  std::printf("  %-34s %11.1f %10.1f\n", "Wheel bets per run",
              betsPerRun / gamesOrOne, kTargetBetsPerRun);
}

// Parkour: the bot plays every hand-made level and prints one line per level.
void playParkour(int gamesPerSetup, unsigned int& seed, Report& report) {
  printTableHeader("PARKOUR");
  for (int level = 0; level < parkourLevelCount(); level++) {
    const std::string label = parkourLevelName(level);
    Tally tally;
    for (int i = 0; i < gamesPerSetup; i++) {
      const GameSetup setup = makeParkourSetup(level);
      const unsigned int gameSeed = seed;
      seed++;
      const Game game = playSolo(setup, gameSeed, "Parkour " + label, kTimeLimit, report);
      tally.add(game);
      // Remember each win so the coverage checklist can show the level is beatable.
      if (game.status() == GameStatus::Won) report.extras["Parkour won: " + label]++;
    }
    tally.print(label);
  }
}

// Nobody touches the keyboard. An unattended Parkour snake must crash and
// end the attempt. In Freeplay a crash never ends the run, so there the
// game must still be going after a minute (with nothing won).
void playHandsOff(int gamesPerSetup, unsigned int& seed, Report& report) {
  // The list of setups to try: one Freeplay map and every Parkour level.
  // A std::pair glues two values together; here `first` is the name shown
  // in the table and `second` is the setup itself.
  const std::string freeplay = "Freeplay 20x20";
  std::vector<std::pair<std::string, GameSetup>> setups;
  setups.push_back({freeplay, makeFreeplaySetup(GameMap::fromShape(MapShape::Rectangle, 20, 20))});
  for (int level = 0; level < parkourLevelCount(); level++) {
    setups.push_back({std::string("Parkour ") + parkourLevelName(level), makeParkourSetup(level)});
  }

  printTableHeader("HANDS-OFF  (no input at all, one minute)");
  for (const auto& entry : setups) {
    const std::string& name = entry.first;
    const GameSetup& setup = entry.second;
    Tally tally;
    for (int i = 0; i < gamesPerSetup; i++) {
      // Run the game for a minute without any bot: only update() is called.
      const unsigned int gameSeed = seed;
      seed++;
      seedRandom(gameSeed);
      Game game(setup);
      while (isStillPlaying(game) && game.elapsedSeconds() < kHandsOffSeconds) {
        game.update(kFrameTime);
      }

      // Freeplay must survive the minute; Parkour must have crashed.
      const bool isFreeplay = name == freeplay;
      if (isFreeplay && game.status() == GameStatus::Lost) {
        report.addProblem("Hands-off " + name, gameSeed, "a Freeplay crash ended the run");
      }
      if (!isFreeplay && game.status() != GameStatus::Lost) {
        report.addProblem("Hands-off " + name, gameSeed, "an idle snake did not crash");
      }
      report.addGame(game);
      tally.add(game);
    }
    tally.print(name);
  }
}

// ===========================================================================
// The coverage checklist
// ===========================================================================

// Prints one checklist line: the mechanic, how often it happened, and a
// verdict. Returns 1 if the mechanic never happened and 0 otherwise, so the
// caller can add the result to its count of missing mechanics.
int printCoverageLine(const std::string& mechanic, int count) {
  // `a ? b : c` is a short if/else: it gives b when a is true, otherwise c.
  const char* verdict = count > 0 ? "ok" : "NEVER HAPPENED";
  std::printf("  %-38s %8d  %s\n", mechanic.c_str(), count, verdict);
  if (count > 0) return 0;
  return 1;
}

// Looks a name up in one of the report's tables and returns its count, or 0
// if the name was never stored. (Writing counts[name] is not allowed on a
// const map, because it would add the missing name.)
int countFor(const std::map<std::string, int>& counts, const std::string& name) {
  // find() returns a position in the map, or end() if the name is not there.
  // `auto` lets the compiler fill in the long type name of that position.
  const auto found = counts.find(name);
  if (found == counts.end()) return 0;
  return found->second;
}

// Prints the whole checklist. Returns how many mechanics were never seen.
int printCoverage(const Report& report) {
  const GameStats& totals = report.totals;
  int missing = 0;

  std::printf("\nCOVERAGE  (how often each mechanic happened, all games together)\n");

  // One line per kind of item. The loop number is turned back into an
  // ItemType with static_cast to look up the item's name.
  for (int i = 0; i < kItemTypeCount; i++) {
    // VIP Points are switched off for now, so none can be picked up.
    if (static_cast<ItemType>(i) == ItemType::XpOrb) continue;
    const std::string name = std::string("Picked up: ") + itemName(static_cast<ItemType>(i));
    missing += printCoverageLine(name, totals.itemsCollected[i]);
  }

  // The mechanics that have a counter of their own in GameStats.
  missing += printCoverageLine("Magnet pulled an item in", totals.magnetAbsorbed);
  missing += printCoverageLine("Portal trip", totals.portalTrips);
  missing += printCoverageLine("Tarnished Chip absorbed a crash", totals.protectionRespawns);
  missing += printCoverageLine("Invincible snake bumped a wall", totals.invincibleBumps);

  // Round ends: money kept, and each colour bet both won and lost. Green
  // wins only once in 37 spins, so for green it is enough that it was bet.
  const int keep = static_cast<int>(RoundChoice::Keep);
  const int red = static_cast<int>(RoundChoice::Red);
  const int black = static_cast<int>(RoundChoice::Black);
  const int green = static_cast<int>(RoundChoice::Green);
  missing += printCoverageLine("Round kept", totals.roundsWon[keep]);
  missing += printCoverageLine("Red bet won", totals.roundsWon[red]);
  missing += printCoverageLine("Red bet lost", totals.roundsLost[red]);
  missing += printCoverageLine("Black bet won", totals.roundsWon[black]);
  missing += printCoverageLine("Black bet lost", totals.roundsLost[black]);
  missing += printCoverageLine("Green 0 bet placed",
                               totals.roundsWon[green] + totals.roundsLost[green]);

  // Slot machine: every kind of result.
  missing += printCoverageLine("Slot machine: no match", totals.slotSpins[0]);
  missing += printCoverageLine("Slot machine: pair", totals.slotSpins[1]);
  missing += printCoverageLine("Slot machine: three of a kind", totals.slotSpins[2]);

  // Freeplay crashes cost round money; only Parkour (walls) ends in a real
  // death. Which thing the snake hits varies a lot from run to run, so the
  // check is on all Freeplay crashes together.
  int freeplayCrashes = 0;
  for (int i = 0; i < kDeathCauseCount; i++) freeplayCrashes += totals.crashes[i];
  missing += printCoverageLine("Freeplay crash cost round money", freeplayCrashes);
  const int wallDeaths = countFor(report.deaths, deathCauseName(DeathCause::Wall));
  missing += printCoverageLine("Parkour ended: hit a wall", wallDeaths);

  // Mode results. Listed by name so a result that never happened still shows.
  std::vector<std::string> modeResults = {
      "Freeplay: Debt cleared"};
  for (int level = 0; level < parkourLevelCount(); level++) {
    modeResults.push_back(std::string("Parkour won: ") + parkourLevelName(level));
  }
  for (const std::string& name : modeResults) {
    missing += printCoverageLine(name, countFor(report.extras, name));
  }
  return missing;
}

}  // namespace

// The program starts here. `argc` is how many words were typed on the command
// line (the program's name counts as the first) and `argv` holds those words
// as text.
int main(int argc, char** argv) {
  // Usage: playtest [games per setup] [first seed]
  // std::atoi turns text into a number. Without arguments: 5 games, seed 1.
  int gamesPerSetup = 5;
  if (argc > 1) gamesPerSetup = std::max(1, std::atoi(argv[1]));  // At least one game.
  unsigned int seed = 1;
  if (argc > 2) seed = static_cast<unsigned int>(std::atoi(argv[2]));

  // %d prints an int and %u an unsigned int.
  std::printf("All-In Anaconda playtest: %d games per setup, first seed %u\n", gamesPerSetup,
              seed);

  // Play all the games. Each function prints its own table and advances `seed`.
  Report report;
  playFreeplay(gamesPerSetup, seed, report);
  playParkour(gamesPerSetup, seed, report);
  playHandsOff(gamesPerSetup, seed, report);

  const int missing = printCoverage(report);

  // List the broken rules that findBrokenRule reported, if any.
  std::printf("\nRULE CHECKS  (run after every frame of every game)\n");
  if (report.problemCount == 0) {
    std::printf("  No broken rules in %d games.\n", report.gamesPlayed);
  } else {
    std::printf("  %d games broke a rule:\n", report.problemCount);
    for (const std::string& problem : report.problems) std::printf("  - %s\n", problem.c_str());
  }

  // Pass only if no rule broke and every mechanic happened. The return value
  // is the program's exit code: 0 means success, 1 tells `make` it failed.
  const bool passed = report.problemCount == 0 && missing == 0;
  std::printf("\nRESULT: %s\n", passed ? "PASS" : "FAIL");
  return passed ? 0 : 1;
}
