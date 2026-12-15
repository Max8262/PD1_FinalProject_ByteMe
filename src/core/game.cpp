// game.cpp
// The rules of the game. Everything that happens while playing is decided
// here: how the snake moves, what a crash costs, what each item does, when
// new items appear, when a round ends, and what the roulette wheel and the
// slot machine do to the player's money.
//
// How one frame works (see Game::update):
//   1. count down the timers (effects, item lifetimes, spawning),
//   2. move the snake one cell whenever enough time has passed (Game::step),
//   3. after each move, handle what the head ran into or picked up.
#include "core/game.h"

#include <algorithm>  // std::min and std::max

#include "core/game_config.h"
#include "core/random.h"

// Everything inside "namespace { }" can only be used in this file.
namespace {

// How many entries a list has, as an int. (size() returns an unsigned type,
// which is awkward to compare with the ints used everywhere else.)
int countOf(const std::vector<Vec2i>& list) {
  return static_cast<int>(list.size());
}

}  // namespace

// ===========================================================================
// Setup
// ===========================================================================

// Starts a new game on the given map with the given rules.
// The part after the colon copies the map and the rules into this Game
// before the body runs.
Game::Game(const GameSetup& setup) : map_(setup.map), rules_(setup.rules) {
  // Place the snake near the centre of the map.
  const Vec2i start = findSpawnCell();
  snake_.reset(start, pickOpenDirection(start), config::startLength);

  percentage_ = config::startPercentage;

  // Start the countdown to the first booster.
  boosterTimer_ = config::boosterSpawnInterval;

  // The game starts with a couple of Snake Dollars already on the map.
  for (int i = 0; i < rules_.coinsOnMap; i++) spawnItem(ItemType::Coin, false, 0.0f);
  coinTimer_ = config::coinSpawnInterval;

  // Calling this with "0 seconds passed" puts the first apples on the map.
  updateSpawning(0.0f);
}

// ===========================================================================
// Player input
// ===========================================================================

// The player pressed a direction key.
void Game::steer(Direction pressed) {
  // Crooked Dealer (reverse control): every key does the opposite.
  if (effects_.active(EffectType::ReverseControl)) {
    pressed = opposite(pressed);
  }
  // The snake remembers the turn and uses it on its next step.
  snake_.queueTurn(pressed);
}

// The player answered the round-end screen: Keep the round's money, or bet
// it on Red, Black or Green.
RoundResult Game::chooseRound(RoundChoice choice) {
  if (status_ != GameStatus::AwaitingRoundChoice) return RoundResult();  // Not on that screen.

  // Spin the wheel (casino.cpp) and bank whatever came out of it.
  const RoundResult result = playRound(choice, roundMoney_);
  score_ += result.banked;

  const int choiceIndex = static_cast<int>(choice);  // Keep = 0, Red = 1, Black = 2, Green = 3.
  if (result.won) {
    stats_.roundsWon[choiceIndex]++;
  } else {
    stats_.roundsLost[choiceIndex]++;
  }

  // Start the next round.
  roundNumber_++;

  // A Jackpot Apple that was not eaten goes away when the day ends.
  removeJackpotApples();

  roundMoney_ = 0;
  applesThisRound_ = 0;

  // Every new round starts with the snake back at its original length: cut
  // segments off the tail until only the starting ones are left.
  snake_.shrink(snake_.length(), config::startLength);

  status_ = GameStatus::Running;
  checkWinCondition();  // The banked money may have paid off the Debt.

  // Each round is a new day at the casino.
  if (status_ == GameStatus::Running) announce("DAY " + std::to_string(roundNumber_));
  return result;
}

// The player picked what the slot machine should raise: the next round's
// coin value, or the Percentage.
SlotResult Game::spinSlot(SlotTarget target) {
  if (status_ != GameStatus::AwaitingSlotChoice) return SlotResult();  // Not on that screen.

  const SlotResult result = spinSlotMachine(target);  // Roll the three reels.
  stats_.slotSpins[static_cast<int>(result.outcome)]++;

  // A Jackpot Apple always helps. With no match the boost is small, a pair
  // gives more and three of a kind the most.
  float valueBoost = config::slotSmallBoost;
  int percentGain = config::slotSmallPercent;
  if (result.outcome == SlotOutcome::Pair) {
    valueBoost = config::slotPairBoost;
    percentGain = config::slotPairPercent;
  }
  if (result.outcome == SlotOutcome::Triple) {
    valueBoost = config::slotTripleBoost;
    percentGain = config::slotTriplePercent;
  }

  if (target == SlotTarget::CoinValue) {
    // The boost works straight away, on every coin collected from now on,
    // and it is kept for the rest of the game. Boosts multiply: x1.3 and
    // then x1.3 again gives x1.69. std::min stops it at the maximum.
    coinBoost_ = std::min(coinBoost_ * valueBoost, config::maxCoinBoost);
  } else {
    percentage_ = std::min(percentage_ + percentGain, config::maxPercentage);
  }

  status_ = GameStatus::Running;
  return result;
}

// ===========================================================================
// Simulation
// ===========================================================================

// Advances the game by `dt` seconds. Called once per frame (dt is about
// 1/60 of a second).
void Game::update(float dt) {
  // Nothing moves while a gambling screen is open, or after the game has
  // been won.
  if (status_ != GameStatus::Running) return;

  // Clocks.
  elapsedSeconds_ += dt;
  announcementAge_ += dt;

  // Timed systems.
  effects_.update(dt);       // Running effects count down.
  updateItemLifetimes(dt);   // Old boosters disappear.
  updateSpawning(dt);        // New items appear.

  // The snake does not move every frame. It moves one whole cell each time
  // `moveTimer_` has collected enough time for a step. The loop allows more
  // than one step if a frame took unusually long.
  moveTimer_ += dt;
  while (status_ == GameStatus::Running && moveTimer_ >= currentMoveInterval()) {
    moveTimer_ -= currentMoveInterval();
    step();
  }
}

// Seconds between two steps of the snake right now. A smaller number means
// a faster snake.
float Game::currentMoveInterval() const {
  float interval = rules_.moveInterval;

  // Every apple eaten this round makes the snake 5% faster than it was: the
  // wait between moves is divided by 1.05 once per apple.
  for (int apple = 0; apple < applesThisRound_; apple++) {
    interval /= 1.0f + config::appleSpeedGain;
  }

  if (effects_.active(EffectType::SpeedUp)) interval *= config::speedUpFactor;
  if (effects_.active(EffectType::SpeedDown)) interval *= config::speedDownFactor;
  return interval;
}

// Moves the snake one cell and deals with whatever it runs into.
void Game::step() {
  snake_.applyQueuedTurn();                       // Use the turn the player asked for.
  const Vec2i next = snake_.nextHeadPosition();   // The cell the head is about to enter.
  const bool invincible = effects_.active(EffectType::Invincible);

  // 1. Is the next cell outside the map?
  if (!map_.isWalkable(next)) {
    if (invincible) {
      // An invincible snake just stops and waits for the player to turn.
      stats_.invincibleBumps++;
      return;
    } else {
      handleCrash(CrashCause::OffMap);
      return;
    }
  }

  // 2. Move, then check whether the head ran into the snake's own body.
  snake_.advanceTo(next);
  if (snake_.headHitsBody() && !invincible) {
    handleCrash(CrashCause::OwnBody);
    return;
  }

  // 3. Pick up whatever lies on the cell the head just entered.
  const int itemIndex = findItemAt(snake_.head());
  if (itemIndex >= 0) collectItem(itemIndex);

  // 4. With a Chip Magnet, nearby coins fly to the snake as well.
  if (effects_.active(EffectType::Magnet)) attractNearbyCoins();
}

// The snake crashed. That never ends the run; what it costs depends on
// whether a Tarnished Chip is active.
void Game::handleCrash(CrashCause cause) {
  // A Tarnished Chip absorbs the crash completely and is used up.
  if (effects_.active(EffectType::Protection)) {
    effects_.clear(EffectType::Protection);
    stats_.protectionRespawns++;
    respawnAtCenter();
    announce("SAVED!");
    return;
  }

  // Otherwise the day starts over. The pot of this round is lost (banked money
  // is safe), the snake is back to its original length at the centre of the
  // map, and the apple count goes back to zero.
  const int lost = roundMoney_;
  roundMoney_ = 0;
  stats_.crashes[static_cast<int>(cause)]++;
  snake_.shrink(snake_.length(), config::startLength);
  applesThisRound_ = 0;
  removeJackpotApples();  // An uneaten Jackpot Apple is lost too.
  respawnAtCenter();

  // Remember the crash so the screen can go black and show what it cost.
  crashCount_++;
  lastCrashLoss_ = lost;
}

// Puts the snake back on the centre of the map, keeping its length, with a
// few seconds of invincibility to get going again.
void Game::respawnAtCenter() {
  const Vec2i spawn = findSpawnCell();
  snake_.reset(spawn, pickOpenDirection(spawn), snake_.length());
  effects_.start(EffectType::Invincible, config::respawnInvincibility);
}

// Ends the game with a win once the Debt has been paid off.
void Game::checkWinCondition() {
  if (status_ != GameStatus::Running) return;
  if (score_ >= rules_.goalScore) status_ = GameStatus::Won;
}

// ===========================================================================
// Items
// ===========================================================================

// Position in the item list of the item lying on `cell`, or -1 if none.
int Game::findItemAt(Vec2i cell) const {
  for (int i = 0; i < static_cast<int>(items_.size()); i++) {
    if (items_[i].position == cell) return i;
  }
  return -1;
}

// How many items of one type are on the map.
int Game::countItems(ItemType type) const {
  int count = 0;
  for (const Item& item : items_) {
    if (item.type == type) count++;
  }
  return count;
}

// The cells where something new may appear: floor with no snake and no item
// on it. Dead ends are left out, because a snake that goes in to fetch an
// item cannot turn around. They are only used if the map has nothing else.
std::vector<Vec2i> Game::freeCells() const {
  const std::vector<bool> deadEnd = map_.deadEndCells();  // One true/false per cell.
  std::vector<Vec2i> goodCells;
  std::vector<Vec2i> deadEndCells;

  for (int y = 0; y < map_.height(); y++) {
    for (int x = 0; x < map_.width(); x++) {
      const Vec2i cell = {x, y};
      const bool isFree =
          map_.isWalkable(cell) && !snake_.occupies(cell) && findItemAt(cell) < 0;
      if (!isFree) continue;

      // The dead-end list is stored row by row, so cell (x, y) is entry
      // number y * width + x.
      if (deadEnd[y * map_.width() + x]) {
        deadEndCells.push_back(cell);
      } else {
        goodCells.push_back(cell);
      }
    }
  }

  if (goodCells.empty()) return deadEndCells;
  return goodCells;
}

// Puts a new item on a random free cell. Returns false if the map is full.
// `expires` says whether it disappears after `lifetime` seconds.
bool Game::spawnItem(ItemType type, bool expires, float lifetime) {
  const std::vector<Vec2i> cells = freeCells();
  if (cells.empty()) return false;

  Item item;
  item.type = type;
  item.position = cells[randomInt(0, countOf(cells) - 1)];
  item.expires = expires;
  item.lifetime = lifetime;
  items_.push_back(item);
  return true;
}

// Puts one random booster on the map.
void Game::spawnRandomBooster() {
  // "static const" means this list is created once and never changes.
  static const ItemType boosterTypes[] = {
      ItemType::SpeedUp,       ItemType::SpeedDown,  ItemType::ReverseControl,
      ItemType::HeadInversion, ItemType::Protection, ItemType::Portal,
      ItemType::Magnet};
  const ItemType type = boosterTypes[randomInt(0, 6)];  // 7 types: index 0 to 6.

  if (type == ItemType::Portal) {
    // Back Doors come in pairs, and only one pair exists at a time.
    if (countItems(ItemType::Portal) == 0) spawnPortalPair();
  } else {
    spawnItem(type, true, config::boosterLifetime);
  }
}

// Adds one Back Door (portal) at `position`. Two portals with the same link
// id lead to each other.
void Game::addPortal(Vec2i position, int linkId) {
  Item portal;
  portal.type = ItemType::Portal;
  portal.position = position;
  portal.expires = true;
  portal.lifetime = config::boosterLifetime;
  portal.linkId = linkId;
  items_.push_back(portal);
}

// Puts a linked pair of Back Doors on the map, far apart from each other.
void Game::spawnPortalPair() {
  const std::vector<Vec2i> cells = freeCells();
  if (cells.size() < 2) return;
  const Vec2i entrance = cells[randomInt(0, countOf(cells) - 1)];

  // The two must be at least this many steps apart. A longer snake needs a
  // bigger gap. The limit of (width + height) / 3 keeps this possible on
  // small maps.
  const int wanted = config::portalBaseDistance + snake_.length() / 2;
  const int mapLimit = (map_.width() + map_.height()) / 3;
  const int minDistance = std::min(wanted, mapLimit);

  // Collect every free cell that is far enough from the entrance.
  std::vector<Vec2i> exits;
  for (Vec2i cell : cells) {
    if (manhattanDistance(cell, entrance) >= minDistance) exits.push_back(cell);
  }
  if (exits.empty()) return;
  const Vec2i exit = exits[randomInt(0, countOf(exits) - 1)];

  addPortal(entrance, nextPortalLinkId_);
  addPortal(exit, nextPortalLinkId_);
  nextPortalLinkId_++;  // The next pair gets a new id.
}

// The snake's head reached item number `index`: remove it from the map and
// apply what it does.
void Game::collectItem(int index) {
  const Item item = items_[index];       // Keep a copy before removing it.
  items_.erase(items_.begin() + index);  // Take it off the map.
  stats_.itemsCollected[static_cast<int>(item.type)]++;

  switch (item.type) {
    case ItemType::Coin:
      collectCoin();
      break;
    case ItemType::Apple:
      eatApple();
      break;
    case ItemType::JackpotApple:
      // Open the slot machine screen.
      status_ = GameStatus::AwaitingSlotChoice;
      break;
    case ItemType::SpeedUp:
      // Hot Streak replaces Cold Feet rather than cancelling out with it.
      effects_.clear(EffectType::SpeedDown);
      effects_.start(EffectType::SpeedUp, config::speedDuration);
      announce("SPEED UP!");
      break;
    case ItemType::SpeedDown:
      effects_.clear(EffectType::SpeedUp);
      effects_.start(EffectType::SpeedDown, config::speedDuration);
      announce("SPEED DOWN!");
      break;
    case ItemType::ReverseControl:
      effects_.start(EffectType::ReverseControl, config::reverseDuration);
      announce("INVERTED!");
      break;
    case ItemType::HeadInversion:
      snake_.reverse();  // The tail becomes the head.
      announce("HEAD SWAP!");
      break;
    case ItemType::Protection:
      effects_.start(EffectType::Protection, config::protectionDuration);
      announce("PROTECTED!");
      break;
    case ItemType::Portal:
      usePortal(item.linkId);
      break;
    case ItemType::Magnet:
      effects_.start(EffectType::Magnet, config::magnetDuration);
      announce("MAGNET!");
      break;
  }
}

// What the next coin is worth. That depends on how much of the Debt is paid
// and on this round's coin value (see casino.h).
int Game::coinValue() const {
  return coinWorth(score_, coinBoost_);
}

// A Snake Dollar was eaten. It only gives money; growing belongs to apples.
void Game::collectCoin() {
  // The money goes into this round's pot, not into the bank yet.
  // It is banked (or gambled) when the round ends; see chooseRound.
  roundMoney_ += coinValue();
}

// A normal apple was eaten: the snake grows by one. Apples also drive the
// game forward: every 10 bring a Jackpot Apple, and 20 end the round.
void Game::eatApple() {
  snake_.grow(1);

  // After 20 apples the round ends and the player must Keep or Gamble.
  applesThisRound_++;
  if (applesThisRound_ >= config::applesPerRound) {
    status_ = GameStatus::AwaitingRoundChoice;
  }

}

// The head has just entered one Back Door of a pair (collectItem already
// removed that one). Move the head to the other door, then remove it too.
void Game::usePortal(int linkId) {
  for (int i = 0; i < static_cast<int>(items_.size()); i++) {
    const bool isPartner = items_[i].type == ItemType::Portal && items_[i].linkId == linkId;
    if (!isPartner) continue;

    snake_.moveHeadTo(items_[i].position);
    stats_.portalTrips++;
    items_.erase(items_.begin() + i);
    announce("TELEPORT!");
    return;
  }
}

// Chip Magnet: Snake Dollars close to any part of the snake are collected
// without the head having to reach them.
void Game::attractNearbyCoins() {
  // Go through the list backwards: collecting an item removes it from the
  // list, and going backwards means the items still to check do not move.
  for (int i = static_cast<int>(items_.size()) - 1; i >= 0; i--) {
    const Item& item = items_[i];
    if (item.type != ItemType::Coin) continue;  // The magnet only pulls money.

    // Is any segment of the snake close enough?
    for (Vec2i segment : snake_.body()) {
      if (manhattanDistance(segment, item.position) <= config::magnetRadius) {
        stats_.magnetAbsorbed++;
        collectItem(i);
        break;  // This item is gone; move on to the next one.
      }
    }
  }
}

// ===========================================================================
// Timed systems (run every frame from update)
// ===========================================================================

// Boosters only stay for a while. Count their time down and remove the ones
// that have run out.
void Game::updateItemLifetimes(float dt) {
  // Backwards, so that removing an item does not skip the one after it.
  for (int i = static_cast<int>(items_.size()) - 1; i >= 0; i--) {
    if (!items_[i].expires) continue;  // Coins and apples stay until eaten.
    items_[i].lifetime -= dt;
    if (items_[i].lifetime <= 0.0f) items_.erase(items_.begin() + i);
  }
}

// Takes every Jackpot Apple off the map. Used when the day ends and after a
// crash.
void Game::removeJackpotApples() {
  // Backwards, so that removing an item does not skip the one after it.
  for (int i = static_cast<int>(items_.size()) - 1; i >= 0; i--) {
    if (items_[i].type == ItemType::JackpotApple) items_.erase(items_.begin() + i);
  }
}

// Makes new items appear. Each kind has its own countdown.
void Game::updateSpawning(float dt) {
  // Once a second two dice are rolled, one for coins and one for Jackpot
  // Apples.
  // Snake Dollars: roll the Percentage. If the roll succeeds
  // (and the map is not already full of them) a new one appears.
  coinTimer_ -= dt;
  if (coinTimer_ <= 0.0f) {
    coinTimer_ = config::coinSpawnInterval;
    const bool roomForMore = countItems(ItemType::Coin) < config::maxCoinsOnMap;
    const float spawnChance = percentage_ / 100.0f;
    if (roomForMore && randomChance(spawnChance)) {
      spawnItem(ItemType::Coin, false, 0.0f);
    }

    // Jackpot Apples: the same once-a-second roll, with a 1 in 90 chance, so
    // one appears about every 90 seconds. Only one can be on the map at a
    // time.
    const bool noJackpotOnMap = countItems(ItemType::JackpotApple) == 0;
    if (noJackpotOnMap && randomChance(config::jackpotSpawnChance)) {
      spawnItem(ItemType::JackpotApple, false, 0.0f);
    }
  }

  // Apples: always keep the same number on the map.
  while (countItems(ItemType::Apple) < rules_.applesOnMap) {
    const bool placed = spawnItem(ItemType::Apple, false, 0.0f);
    if (!placed) break;  // The map is full.
  }

  // Boosters: one every few seconds, up to a maximum on the map.
  boosterTimer_ -= dt;
  if (boosterTimer_ <= 0.0f) {
    boosterTimer_ = config::boosterSpawnInterval;

    // Everything on the map that is not a coin, apple or Jackpot Apple is a
    // booster.
    const int notBoosters = countItems(ItemType::Coin) + countItems(ItemType::Apple) +
                            countItems(ItemType::JackpotApple);
    const int boosters = static_cast<int>(items_.size()) - notBoosters;
    if (boosters < config::maxBoosters) spawnRandomBooster();
  }

}

// ===========================================================================
// Helpers
// ===========================================================================

// The floor cell closest to the centre of the map that has no item on it.
// This is where the snake starts and where it comes back after a crash.
Vec2i Game::findSpawnCell() const {
  const Vec2i center = map_.center();
  Vec2i best = center;
  int bestDistance = -1;  // -1 means "nothing found yet".

  for (int y = 0; y < map_.height(); y++) {
    for (int x = 0; x < map_.width(); x++) {
      const Vec2i cell = {x, y};
      if (!map_.isWalkable(cell)) continue;
      if (findItemAt(cell) >= 0) continue;

      const int distance = manhattanDistance(cell, center);
      if (bestDistance < 0 || distance < bestDistance) {
        best = cell;
        bestDistance = distance;
      }
    }
  }
  return best;
}

// The direction with the longest straight stretch of floor ahead. A snake
// that has just been placed faces this way, so the player has as much time
// as possible before the first turn.
Direction Game::pickOpenDirection(Vec2i from) const {
  Direction best = Direction::Right;
  int bestRun = -1;

  for (Direction direction : allDirections) {
    // Count how many floor cells lie in a row in this direction.
    int run = 0;
    Vec2i cell = from + toVector(direction);
    while (map_.isWalkable(cell)) {
      run++;
      cell = cell + toVector(direction);
    }
    if (run > bestRun) {
      best = direction;
      bestRun = run;
    }
  }
  return best;
}

// Sets the short message shown in big text over the board.
void Game::announce(const std::string& text) {
  announcement_ = text;
  announcementAge_ = 0.0f;  // Restart its on-screen time.
}

// True while the message should still be shown.
bool Game::hasAnnouncement() const {
  return !announcement_.empty() && announcementAge_ < config::announcementDuration;
}
