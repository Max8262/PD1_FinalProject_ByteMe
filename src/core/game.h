// game.h
// One running game: a map, a snake, the items on the map and all the rules
// that connect them. This class has no drawing or keyboard code; the UI
// feeds it inputs and reads its state.
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "core/casino.h"
#include "core/effects.h"
#include "core/game_map.h"
#include "core/game_stats.h"
#include "core/item.h"
#include "core/snake.h"

// Switches that turn the PRD's features on or off. Each game mode is just a
// different set of rules (see game_modes.h).
struct GameRules {
  bool boosters = true;         // Speed, reverse, inversion, protection, portal, magnet.
  bool chanceApples = true;
  bool xpOrbs = true;
  bool corruptedBlocks = true;  // Blocks appear when the snake goes hungry.
  bool mapEvents = true;        // Sudden transformation / rotation / scaling.
  bool specialMoves = true;     // Molting and high-risk sacrifice.
  bool rewardChoice = false;    // Comp: eating an apple pauses for a choice.
  bool finiteCoins = false;     // Parkour: win by eating every coin.
  int coinsOnMap = 2;           // Kept topped up unless coins are finite.
  int goalScore = 30;           // Score needed to win.
  float moveInterval = 0.13f;   // Seconds between steps at normal speed.
};

// Everything needed to start a game.
struct GameSetup {
  GameMap map;
  GameRules rules;
  bool hasFixedStart = false;     // Otherwise the snake starts near the centre.
  Vec2i start;
  std::vector<Vec2i> fixedCoins;  // Coins placed by a level instead of randomly.
};

enum class GameStatus { Running, AwaitingRewardChoice, Won, Lost };

class Game {
 public:
  explicit Game(const GameSetup& setup);

  // --- Player input ---
  void steer(Direction pressed);  // Honours the Reverse Control effect.
  bool triggerMolt();             // PRD 3.3. False if on cooldown / disabled.
  bool triggerSacrifice();        // PRD 3.2. False if the snake is too short.

  // --- Simulation ---
  void update(float dt);  // Advances the game by `dt` seconds.

  // --- Comp mode hooks (used by CompMatch) ---
  void resumeAfterRewardChoice();
  bool expandMap();  // False when the map is already at its maximum size.
  void addScore(int points);

  // --- State for the UI and the bot ---
  const GameMap& map() const { return map_; }
  const Snake& snake() const { return snake_; }
  const std::vector<Item>& items() const { return items_; }
  const EffectTimers& effects() const { return effects_; }
  const GameRules& rules() const { return rules_; }
  GameStatus status() const { return status_; }

  int score() const { return score_; }
  int level() const { return level_; }
  int xp() const { return xp_; }
  int coinValue() const;  // Points the next coin is worth.
  int coinsLeft() const { return countItems(ItemType::Coin); }
  float elapsedSeconds() const { return elapsedSeconds_; }
  float hungerFraction() const;  // 0 = just ate, 1 = a block is about to spawn.
  float moltCooldown() const { return moltCooldown_; }
  bool canSacrifice() const;
  int sacrificeStake() const { return snake_.length() / 3; }
  bool nextAppleBoosted() const { return nextAppleBoosted_; }

  // Counters for the playtest bot; see game_stats.h.
  const GameStats& stats() const { return stats_; }

  bool hasAnnouncement() const;
  const std::string& announcement() const { return announcement_; }

 private:
  // One grid step of the snake, including collisions and pickups.
  void step();
  float currentMoveInterval() const;
  void handleFatalCollision(DeathCause cause);
  void respawnAtCenter();
  void checkWinCondition();

  // Items
  int findItemAt(Vec2i cell) const;
  int countItems(ItemType type) const;
  std::vector<Vec2i> freeCells() const;
  bool spawnItem(ItemType type, bool expires, float lifetime);
  void spawnRandomBooster();
  void spawnPortalPair();
  void removeUnlinkedPortals();
  void collectItem(int index);
  void collectCoin();
  void gainXp();
  void applyChanceResult(const ChanceResult& result);
  void usePortal(int linkId);
  void attractNearbyFood();

  // Per-frame systems
  void updateItemLifetimes(float dt);
  void updateSpawning(float dt);
  void updateHunger(float dt);
  void updateShrinkDrain(float dt);
  void updateMapEvents(float dt);
  void spawnCorruptedBlock();

  // Map changes
  void triggerRandomMapEvent();
  bool transformMap();
  void rotateMap(bool clockwise);
  bool shrinkMap();
  void replaceMap(const GameMap& newMap, const std::function<Vec2i(Vec2i)>& relocate);

  // Helpers
  void startMolt(bool forced);
  Vec2i findSpawnCell() const;
  Direction pickOpenDirection(Vec2i from) const;
  void announce(const std::string& text);

  GameMap map_;
  GameRules rules_;
  Snake snake_;
  std::vector<Item> items_;
  EffectTimers effects_;
  GameStatus status_ = GameStatus::Running;
  GameStats stats_;

  int score_ = 0;
  int level_ = 1;
  int xp_ = 0;
  int baseCoinValue_ = 1;     // Raised permanently by winning a sacrifice.
  int coinMultiplier_ = 1;    // Applies while the CoinMultiplier effect runs.
  int growthMultiplier_ = 1;  // Applies while the GrowthBoost effect runs.
  bool nextAppleBoosted_ = false;
  int nextPortalLinkId_ = 1;

  float elapsedSeconds_ = 0.0f;
  float moveTimer_ = 0.0f;
  float boosterTimer_ = 0.0f;
  float appleTimer_ = 0.0f;
  float xpTimer_ = 0.0f;
  float hungerTimer_ = 0.0f;
  float drainTimer_ = 0.0f;
  float mapEventTimer_ = 0.0f;
  bool mapEventWarned_ = false;
  float moltCooldown_ = 0.0f;

  std::string announcement_;
  float announcementAge_ = 0.0f;
};
