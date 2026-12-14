// game.h
// One running game: a map, a snake, the items on the map and all the rules
// that connect them. This class has no drawing or keyboard code. The app
// (src/app) tells it what the player pressed and reads back what to draw.
//
// The rules themselves are in game.cpp.
#pragma once  // Makes sure this file is only included once per source file.

#include <string>
#include <vector>

#include "core/casino.h"
#include "core/effects.h"
#include "core/game_map.h"
#include "core/game_stats.h"
#include "core/item.h"
#include "core/snake.h"

// Switches that turn features on or off. A game mode is just a set of these
// (see game_modes.h). The values written here are the ones Freeplay uses.
struct GameRules {
  bool casino = true;           // The Debt, rounds, the roulette wheel and the slot machine.
  bool boosters = true;         // Speed, reverse, inversion, protection, portal, magnet.
  bool xpOrbs = false;          // VIP Points. Switched off for now.
  bool finiteCoins = false;     // Parkour: win by eating every coin.
  int coinsOnMap = 2;           // Snake Dollars on the map when a Freeplay game starts.
  int applesOnMap = 3;          // Apples kept on the map. 0 = this mode has no apples.
  int goalScore = 1000000;      // Score needed to win. Freeplay: the Debt.
  float moveInterval = 0.20f;   // Seconds between steps at normal speed.
};

// Everything needed to start a game.
struct GameSetup {
  GameMap map;
  GameRules rules;
  bool hasFixedStart = false;     // If false, the snake starts near the centre.
  Vec2i start;                    // Only used when hasFixedStart is true.
  std::vector<Vec2i> fixedCoins;  // Coins placed by a level instead of randomly.
};

// What state the game is in.
enum class GameStatus {
  Running,
  AwaitingRoundChoice,  // 20 apples eaten: Keep the round's money or bet it on the wheel.
  AwaitingSlotChoice,   // A Jackpot Apple was eaten: pick what the slot machine raises.
  Won,
  Lost,
};

class Game {
 public:
  // Starts a new game. "explicit" stops C++ from quietly turning a
  // GameSetup into a Game where one was not asked for.
  explicit Game(const GameSetup& setup);

  // --- What the player can do ---
  void steer(Direction pressed);  // A direction key. Flipped by Crooked Dealer.

  // Answers the round-end screen and returns what happened, so the screen
  // can show the wheel. Only works while status() is AwaitingRoundChoice.
  RoundResult chooseRound(RoundChoice choice);

  // Answers the slot machine screen and returns what the reels showed.
  // Only works while status() is AwaitingSlotChoice.
  SlotResult spinSlot(SlotTarget target);

  // --- Running the game ---
  void update(float dt);  // Advances the game by `dt` seconds. Call every frame.

  // --- What the screen (and the test bot) can read ---
  // These return the game's own data without copying it ("const ...&") and
  // promise not to change the game (the "const" after the brackets).
  const GameMap& map() const { return map_; }
  const Snake& snake() const { return snake_; }
  const std::vector<Item>& items() const { return items_; }
  const EffectTimers& effects() const { return effects_; }
  const GameRules& rules() const { return rules_; }
  GameStatus status() const { return status_; }

  int score() const { return score_; }  // Freeplay: Snake Dollars banked so far.
  int coinValue() const;                // What the next coin is worth.
  int coinsLeft() const { return countItems(ItemType::Coin); }
  float elapsedSeconds() const { return elapsedSeconds_; }

  // --- Rounds and gambling (Freeplay) ---
  int roundMoney() const { return roundMoney_; }        // Collected this round, not banked yet.
  int roundNumber() const { return roundNumber_; }          // 1 for the first round.
  int applesThisRound() const { return applesThisRound_; }  // The round ends at 20.
  float roundCoinValue() const { return roundCoinValue_; }          // This round's multiplier.
  float nextRoundCoinValue() const { return nextRoundCoinValue_; }  // Won on the slot machine.
  // The chance (0..100) that a new Snake Dollar appears each second.
  int percentage() const { return percentage_; }

  // Counters used by the developer playtest tool; see game_stats.h.
  const GameStats& stats() const { return stats_; }

  // The short message shown at the top of the board.
  bool hasAnnouncement() const;
  const std::string& announcement() const { return announcement_; }

 private:
  // Everything below can only be used by the Game class itself.

  // --- Moving and crashing ---
  void step();  // One cell of movement, with collisions and pickups.
  float currentMoveInterval() const;
  void handleFatalCollision(DeathCause cause);
  void respawnAtCenter();
  void checkWinCondition();

  // --- Items ---
  int findItemAt(Vec2i cell) const;
  int countItems(ItemType type) const;
  std::vector<Vec2i> freeCells() const;
  bool spawnItem(ItemType type, bool expires, float lifetime);
  void spawnRandomBooster();
  void spawnPortalPair();
  void addPortal(Vec2i position, int linkId);
  void collectItem(int index);
  void collectCoin();
  void gainVipPoint();
  void eatApple();
  void usePortal(int linkId);
  void attractNearbyFood();

  // --- Timed systems, run every frame ---
  void updateItemLifetimes(float dt);
  void updateSpawning(float dt);

  // --- Helpers ---
  Vec2i findSpawnCell() const;
  Direction pickOpenDirection(Vec2i from) const;
  void announce(const std::string& text);

  // --- The game's data. Names ending in "_" belong to the object. ---
  GameMap map_;
  GameRules rules_;
  Snake snake_;
  std::vector<Item> items_;  // Everything lying on the map.
  EffectTimers effects_;     // Which timed effects are running.
  GameStatus status_ = GameStatus::Running;
  GameStats stats_;

  int score_ = 0;
  int roundMoney_ = 0;        // Snake Dollars collected this round, not banked yet.
  int roundNumber_ = 1;       // Which round is being played, counted from 1.
  int applesThisRound_ = 0;   // Apples eaten this round; the round ends at 20.
  float roundCoinValue_ = 1.0f;      // Multiplies every coin of this round.
  float nextRoundCoinValue_ = 1.0f;  // Set by the slot machine for the coming round.
  int percentage_ = 0;        // Chance (0..100) that a Snake Dollar appears each second.
  int applesTowardJackpot_ = 0;  // Normal apples eaten since the last Jackpot Apple.
  int nextPortalLinkId_ = 1;  // Id for the next pair of Back Doors.

  // Timers, in seconds.
  float elapsedSeconds_ = 0.0f;  // How long the game has been running.
  float moveTimer_ = 0.0f;       // Time collected towards the snake's next step.
  float boosterTimer_ = 0.0f;    // Until the next booster appears.
  float xpTimer_ = 0.0f;         // Until the next VIP Point appears.
  float coinTimer_ = 0.0f;       // Until the next roll for a new Snake Dollar.

  std::string announcement_;
  float announcementAge_ = 0.0f;  // How long the message has been showing.
};
