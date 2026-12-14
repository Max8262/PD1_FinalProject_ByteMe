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

// Switches that turn features on or off. Each game mode is just a different
// set of rules (see game_modes.h). The defaults describe Freeplay.
struct GameRules {
  bool casino = true;           // Snake Dollars, the Debt and Jackpot Apple bets.
  bool boosters = true;         // Speed, reverse, inversion, protection, portal, magnet.
  bool xpOrbs = true;           // VIP Points.
  bool corruptedBlocks = true;  // Blocks appear when the snake goes hungry.
  bool molting = true;          // The player can shed skin (M).
  bool rewardChoice = false;    // Comp: rewards appear; eating one pauses for a choice.
  bool finiteCoins = false;     // Parkour: win by eating every coin.
  int coinsOnMap = 2;           // Kept topped up unless coins are finite.
  int goalScore = 1000000;      // Score needed to win. Freeplay: the Debt.
  float moveInterval = 0.20f;   // Seconds between steps at normal speed.
};

// Everything needed to start a game.
struct GameSetup {
  GameMap map;
  GameRules rules;
  bool hasFixedStart = false;     // Otherwise the snake starts near the centre.
  Vec2i start;
  std::vector<Vec2i> fixedCoins;  // Coins placed by a level instead of randomly.
};

enum class GameStatus {
  Running,
  AwaitingBet,           // Freeplay: the bet menu is open (a Jackpot Apple was eaten).
  AwaitingRewardChoice,  // Comp: the player must decide what a reward becomes.
  Won,
  Lost,
};

class Game {
 public:
  explicit Game(const GameSetup& setup);

  // --- Player input ---
  void steer(Direction pressed);  // Honours the Reverse Control effect.
  bool triggerMolt();             // Shed Skin. False if on cooldown / disabled.
  void placeBet(BetTier tier);    // Answers the bet menu. Ignored when it is not open.

  // --- Simulation ---
  void update(float dt);  // Advances the game by `dt` seconds.

  // --- Comp mode hooks (used by CompMatch) ---
  void resumeAfterRewardChoice();
  bool expandMap();  // Grows the map by one ring. False when the map is already at its maximum size.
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

  // --- Betting (Freeplay) ---
  int coinRung() const { return coinRung_; }  // 0..5 on the Coin Value ladder.
  float betTimeLeft() const { return betTimer_; }
  float betWinChance(BetTier tier) const { return ::betWinChance(tier, level_); }
  int allInStake() const;  // Segments an All-In loses on a Bad Beat.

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
  void usePortal(int linkId);
  void attractNearbyFood();

  // Per-frame systems
  void updateItemLifetimes(float dt);
  void updateSpawning(float dt);
  void updateHunger(float dt);
  void spawnCorruptedBlock();

  // Map expansion
  void replaceMap(const GameMap& newMap, const std::function<Vec2i(Vec2i)>& relocate);

  // Helpers
  void startMolt();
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
  int coinRung_ = 0;  // Position on the Coin Value ladder; moved by bets.
  int nextPortalLinkId_ = 1;

  float elapsedSeconds_ = 0.0f;
  float moveTimer_ = 0.0f;
  float boosterTimer_ = 0.0f;
  float rewardTimer_ = 0.0f;
  float jackpotTimer_ = 0.0f;  // Until the next Jackpot Apple appears.
  float betTimer_ = 0.0f;      // Time left to pick a bet.
  float xpTimer_ = 0.0f;
  float hungerTimer_ = 0.0f;
  float moltCooldown_ = 0.0f;

  std::string announcement_;
  float announcementAge_ = 0.0f;
};
