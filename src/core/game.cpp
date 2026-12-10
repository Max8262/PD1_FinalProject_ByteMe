#include "core/game.h"

#include <algorithm>

#include "core/game_config.h"
#include "core/random.h"

namespace {

// Which kind of obstacle killed the snake.
DeathCause deathCauseFor(Cell obstacle) {
  switch (obstacle) {
    case Cell::Wall:      return DeathCause::Wall;
    case Cell::Corrupted: return DeathCause::CorruptedBlock;
    default:              return DeathCause::OffMap;
  }
}

}  // namespace

// ===========================================================================
// Setup
// ===========================================================================

Game::Game(const GameSetup& setup) : map_(setup.map), rules_(setup.rules) {
  const Vec2i start = setup.hasFixedStart ? setup.start : findSpawnCell();
  snake_.reset(start, pickOpenDirection(start), config::kStartLength);

  for (Vec2i cell : setup.fixedCoins) {
    Item coin;
    coin.type = ItemType::Coin;
    coin.position = cell;
    items_.push_back(coin);
  }

  boosterTimer_ = config::kBoosterSpawnInterval;
  appleTimer_ = config::kAppleSpawnInterval;
  xpTimer_ = config::kXpSpawnInterval;
  mapEventTimer_ = static_cast<float>(
      randomInt(config::kMapEventMinDelay, config::kMapEventMaxDelay));

  updateSpawning(0.0f);  // Puts the first coins on the map.
}

// ===========================================================================
// Player input
// ===========================================================================

void Game::steer(Direction pressed) {
  // Reverse Control swaps W<->S and A<->D (PRD 2.2).
  if (effects_.active(EffectType::ReverseControl)) pressed = opposite(pressed);
  snake_.queueTurn(pressed);
}

bool Game::triggerMolt() {
  if (!rules_.specialMoves || status_ != GameStatus::Running) return false;
  if (moltCooldown_ > 0.0f) return false;
  startMolt(false);
  return true;
}

void Game::startMolt(bool forced) {
  stats_.molts++;
  if (forced) stats_.forcedMolts++;

  // The cloudy-eye period gets longer as the player levels up.
  const float duration = std::min(
      config::kMoltMaxDuration,
      config::kMoltBaseDuration + config::kMoltDurationPerLevel * level_);
  effects_.start(EffectType::CloudyEye, duration);
  moltCooldown_ = config::kMoltCooldown;

  // Molting pays off with one of two benefits.
  if (randomChance(0.5f)) {
    effects_.start(EffectType::MineImmunity, duration + config::kMineImmunityBonus);
    announce("Molted! Corrupted blocks can't hurt you");
  } else {
    nextAppleBoosted_ = true;
    announce("Molted! Your next apple is a sure win");
  }
}

bool Game::canSacrifice() const {
  return rules_.specialMoves && status_ == GameStatus::Running &&
         snake_.length() >= config::kSacrificeMinLength;
}

bool Game::triggerSacrifice() {
  if (!canSacrifice()) return false;

  // The stake is paid up front, win or lose.
  const int staked = snake_.shrink(sacrificeStake(), config::kMinSnakeLength);
  const SacrificeResult result = drawSacrifice(staked, level_ - 1);

  if (result.won) {
    stats_.sacrificesWon++;
    baseCoinValue_ += result.coinValueBonus;
    announce("JACKPOT! Coins are now worth " + std::to_string(baseCoinValue_));
  } else {
    stats_.sacrificesLost++;
    announce("Bust! Lost " + std::to_string(staked) + " segments");
  }
  return true;
}

// ===========================================================================
// Simulation
// ===========================================================================

void Game::update(float dt) {
  if (status_ != GameStatus::Running) return;

  elapsedSeconds_ += dt;
  announcementAge_ += dt;
  moltCooldown_ = std::max(0.0f, moltCooldown_ - dt);

  effects_.update(dt);
  updateItemLifetimes(dt);
  updateSpawning(dt);
  updateHunger(dt);
  updateShrinkDrain(dt);
  updateMapEvents(dt);

  // The snake moves in whole grid steps at a fixed interval.
  moveTimer_ += dt;
  while (status_ == GameStatus::Running && moveTimer_ >= currentMoveInterval()) {
    moveTimer_ -= currentMoveInterval();
    step();
  }
}

float Game::currentMoveInterval() const {
  float interval = rules_.moveInterval;
  if (effects_.active(EffectType::SpeedUp)) interval *= config::kSpeedUpFactor;
  if (effects_.active(EffectType::SpeedDown)) interval *= config::kSpeedDownFactor;
  return interval;
}

void Game::step() {
  snake_.applyQueuedTurn();
  const Vec2i next = snake_.nextHeadPosition();
  const bool invincible = effects_.active(EffectType::Invincible);

  // 1. Is the way blocked by a wall, a corrupted block or the map's edge?
  if (!map_.isWalkable(next)) {
    const Cell obstacle = map_.at(next);
    const bool canSmash = obstacle == Cell::Corrupted &&
                          effects_.active(EffectType::MineImmunity);
    if (canSmash) {
      map_.set(next, Cell::Floor);
      stats_.corruptedSmashed++;
      announce("Smashed a corrupted block!");
    } else if (invincible) {
      stats_.invincibleBumps++;
      return;  // Bump harmlessly and wait for the player to turn.
    } else {
      handleFatalCollision(deathCauseFor(obstacle));
      return;
    }
  }

  // 2. Move, then check whether the head ran into the body.
  snake_.advanceTo(next);
  if (snake_.headHitsBody() && !invincible) {
    handleFatalCollision(DeathCause::OwnBody);
    return;
  }

  // 3. Pick up whatever is on the new head cell.
  const int itemIndex = findItemAt(snake_.head());
  if (itemIndex >= 0) collectItem(itemIndex);
  if (effects_.active(EffectType::Magnet)) attractNearbyFood();

  checkWinCondition();
}

void Game::handleFatalCollision(DeathCause cause) {
  if (effects_.active(EffectType::Protection)) {
    respawnAtCenter();
    return;
  }
  stats_.deathCause = cause;
  status_ = GameStatus::Lost;
}

void Game::respawnAtCenter() {
  // Protection is used up; the snake keeps its length and score (PRD 2.4).
  effects_.clear(EffectType::Protection);
  stats_.protectionRespawns++;
  const Vec2i spawn = findSpawnCell();
  snake_.reset(spawn, pickOpenDirection(spawn), snake_.length());
  effects_.start(EffectType::Invincible, config::kRespawnInvincibility);
  announce("Protection saved you!");
}

void Game::checkWinCondition() {
  if (status_ != GameStatus::Running) return;
  const bool won = rules_.finiteCoins ? coinsLeft() == 0 : score_ >= rules_.goalScore;
  if (won) status_ = GameStatus::Won;
}

// ===========================================================================
// Comp mode hooks
// ===========================================================================

void Game::resumeAfterRewardChoice() {
  if (status_ == GameStatus::AwaitingRewardChoice) status_ = GameStatus::Running;
  checkWinCondition();
}

void Game::addScore(int points) {
  score_ += points;
  checkWinCondition();
}

// ===========================================================================
// Items
// ===========================================================================

int Game::findItemAt(Vec2i cell) const {
  for (int i = 0; i < static_cast<int>(items_.size()); i++) {
    if (items_[i].position == cell) return i;
  }
  return -1;
}

int Game::countItems(ItemType type) const {
  int count = 0;
  for (const Item& item : items_) {
    if (item.type == type) count++;
  }
  return count;
}

// Cells where something new may appear: floor with no snake and no item.
// Dead ends are left out, because fetching an item from one would be fatal;
// they are only used when the map offers nothing else.
std::vector<Vec2i> Game::freeCells() const {
  const std::vector<bool> deadEnd = map_.deadEndCells();
  std::vector<Vec2i> cells;
  std::vector<Vec2i> deadEndCells;
  for (int y = 0; y < map_.height(); y++) {
    for (int x = 0; x < map_.width(); x++) {
      const Vec2i cell = {x, y};
      if (map_.isWalkable(cell) && !snake_.occupies(cell) && findItemAt(cell) < 0) {
        const bool isDeadEnd = deadEnd[y * map_.width() + x];
        (isDeadEnd ? deadEndCells : cells).push_back(cell);
      }
    }
  }
  return cells.empty() ? deadEndCells : cells;
}

bool Game::spawnItem(ItemType type, bool expires, float lifetime) {
  const std::vector<Vec2i> cells = freeCells();
  if (cells.empty()) return false;

  Item item;
  item.type = type;
  item.position = cells[randomInt(0, static_cast<int>(cells.size()) - 1)];
  item.expires = expires;
  item.lifetime = lifetime;
  items_.push_back(item);
  return true;
}

void Game::spawnRandomBooster() {
  static const ItemType kBoosterTypes[] = {
      ItemType::SpeedUp,       ItemType::SpeedDown,  ItemType::ReverseControl,
      ItemType::HeadInversion, ItemType::Protection, ItemType::Portal,
      ItemType::Magnet};
  const ItemType type = kBoosterTypes[randomInt(0, 6)];

  if (type == ItemType::Portal) {
    if (countItems(ItemType::Portal) == 0) spawnPortalPair();
  } else {
    spawnItem(type, true, config::kBoosterLifetime);
  }
}

void Game::spawnPortalPair() {
  const std::vector<Vec2i> cells = freeCells();
  if (cells.size() < 2) return;
  const Vec2i entrance = cells[randomInt(0, static_cast<int>(cells.size()) - 1)];

  // The two portals must be far apart, and further for a longer snake
  // (PRD 2.5). The cap keeps this possible on small maps.
  const int wanted = config::kPortalBaseDistance + snake_.length() / 2;
  const int minDistance = std::min(wanted, (map_.width() + map_.height()) / 3);

  std::vector<Vec2i> exits;
  for (Vec2i cell : cells) {
    if (manhattanDistance(cell, entrance) >= minDistance) exits.push_back(cell);
  }
  if (exits.empty()) return;
  const Vec2i exit = exits[randomInt(0, static_cast<int>(exits.size()) - 1)];

  for (Vec2i position : {entrance, exit}) {
    Item portal;
    portal.type = ItemType::Portal;
    portal.position = position;
    portal.expires = true;
    portal.lifetime = config::kBoosterLifetime;
    portal.linkId = nextPortalLinkId_;
    items_.push_back(portal);
  }
  nextPortalLinkId_++;
}

// A portal whose partner disappeared (for example when the map changed
// shape) leads nowhere, so it is removed too.
void Game::removeUnlinkedPortals() {
  const std::vector<Item> snapshot = items_;
  auto isUnlinked = [&snapshot](const Item& item) {
    if (item.type != ItemType::Portal) return false;
    int partners = 0;
    for (const Item& other : snapshot) {
      if (other.type == ItemType::Portal && other.linkId == item.linkId) partners++;
    }
    return partners < 2;
  };
  items_.erase(std::remove_if(items_.begin(), items_.end(), isUnlinked), items_.end());
}

void Game::collectItem(int index) {
  const Item item = items_[index];
  items_.erase(items_.begin() + index);
  stats_.itemsCollected[static_cast<int>(item.type)]++;

  switch (item.type) {
    case ItemType::Coin:
      collectCoin();
      break;
    case ItemType::XpOrb:
      gainXp();
      break;
    case ItemType::AppleLowRisk:
    case ItemType::AppleHighRisk: {
      hungerTimer_ = 0.0f;
      if (rules_.rewardChoice) {
        // Comp mode: the match decides what the reward becomes.
        status_ = GameStatus::AwaitingRewardChoice;
      } else if (nextAppleBoosted_ || item.type == ItemType::AppleHighRisk) {
        applyChanceResult(drawHighRiskApple(level_ - 1, nextAppleBoosted_));
        nextAppleBoosted_ = false;
      } else {
        applyChanceResult(drawLowRiskApple());
      }
      break;
    }
    case ItemType::SpeedUp:
      effects_.clear(EffectType::SpeedDown);
      effects_.start(EffectType::SpeedUp, config::kSpeedDuration);
      announce("Speed up!");
      break;
    case ItemType::SpeedDown:
      effects_.clear(EffectType::SpeedUp);
      effects_.start(EffectType::SpeedDown, config::kSpeedDuration);
      announce("Slowed down");
      break;
    case ItemType::ReverseControl:
      effects_.start(EffectType::ReverseControl, config::kReverseDuration);
      announce("Controls reversed!");
      break;
    case ItemType::HeadInversion:
      snake_.reverse();
      announce("Head inversion!");
      break;
    case ItemType::Protection:
      effects_.start(EffectType::Protection, config::kProtectionDuration);
      announce("Protected");
      break;
    case ItemType::Portal:
      usePortal(item.linkId);
      break;
    case ItemType::Magnet:
      effects_.start(EffectType::Magnet, config::kMagnetDuration);
      announce("Magnet!");
      break;
  }
}

int Game::coinValue() const {
  const bool multiplied = effects_.active(EffectType::CoinMultiplier);
  return baseCoinValue_ * (multiplied ? coinMultiplier_ : 1);
}

void Game::collectCoin() {
  score_ += coinValue();
  const bool boosted = effects_.active(EffectType::GrowthBoost);
  snake_.grow(boosted ? growthMultiplier_ : 1);
  hungerTimer_ = 0.0f;
}

void Game::gainXp() {
  xp_++;
  if (xp_ < config::kXpPerLevel) return;
  xp_ = 0;
  level_++;
  stats_.levelUps++;
  announce("Level " + std::to_string(level_) + "! Better odds");
}

void Game::applyChanceResult(const ChanceResult& result) {
  stats_.chanceOutcomes[static_cast<int>(result.outcome)]++;
  const std::string amount = std::to_string(result.magnitude);
  switch (result.outcome) {
    case ChanceOutcome::GrowthBurst:
      snake_.grow(result.magnitude);
      announce("Apple: grew by " + amount);
      break;
    case ChanceOutcome::GrowthBoost:
      growthMultiplier_ = result.magnitude;
      effects_.start(EffectType::GrowthBoost, config::kGrowthBoostDuration);
      announce("Apple: growth x" + amount);
      break;
    case ChanceOutcome::CoinMultiplier:
      coinMultiplier_ = result.magnitude;
      effects_.start(EffectType::CoinMultiplier, config::kCoinMultiplierDuration);
      announce("Apple: coins x" + amount);
      break;
    case ChanceOutcome::Invincibility:
      effects_.start(EffectType::Invincible, config::kAppleInvincibility);
      announce("Apple: invincible!");
      break;
    case ChanceOutcome::Protection:
      effects_.start(EffectType::Protection, config::kProtectionDuration);
      announce("Apple: protection!");
      break;
    case ChanceOutcome::ShrinkBurst: {
      const int lost = snake_.shrink(result.magnitude, config::kMinSnakeLength);
      announce("Bad apple: shrank by " + std::to_string(lost));
      break;
    }
    case ChanceOutcome::ShrinkDrain:
      effects_.start(EffectType::ShrinkDrain, config::kShrinkDrainDuration);
      drainTimer_ = 0.0f;
      announce("Bad apple: you are shrinking");
      break;
  }
}

// The head has just entered one portal of a pair (already removed from the
// item list). It comes out of the other one, which then disappears too.
void Game::usePortal(int linkId) {
  for (int i = 0; i < static_cast<int>(items_.size()); i++) {
    if (items_[i].type == ItemType::Portal && items_[i].linkId == linkId) {
      snake_.moveHeadTo(items_[i].position);
      stats_.portalTrips++;
      items_.erase(items_.begin() + i);
      announce("Whoosh!");
      return;
    }
  }
}

// Magnet (PRD 2.7): coins and XP orbs close to any segment are absorbed.
void Game::attractNearbyFood() {
  // Walk backwards because collecting removes the item from the list.
  for (int i = static_cast<int>(items_.size()) - 1; i >= 0; i--) {
    const Item& item = items_[i];
    if (item.type != ItemType::Coin && item.type != ItemType::XpOrb) continue;

    for (Vec2i segment : snake_.body()) {
      if (manhattanDistance(segment, item.position) <= config::kMagnetRadius) {
        stats_.magnetAbsorbed++;
        collectItem(i);
        break;
      }
    }
  }
}

// ===========================================================================
// Per-frame systems
// ===========================================================================

void Game::updateItemLifetimes(float dt) {
  for (Item& item : items_) {
    if (item.expires) item.lifetime -= dt;
  }
  auto isExpired = [](const Item& item) { return item.expires && item.lifetime <= 0.0f; };
  items_.erase(std::remove_if(items_.begin(), items_.end(), isExpired), items_.end());
}

void Game::updateSpawning(float dt) {
  // Coins: always keep a fixed number on the map (except in Parkour).
  if (!rules_.finiteCoins) {
    while (countItems(ItemType::Coin) < rules_.coinsOnMap) {
      if (!spawnItem(ItemType::Coin, false, 0.0f)) break;  // Map is full.
    }
  }

  if (rules_.boosters) {
    boosterTimer_ -= dt;
    if (boosterTimer_ <= 0.0f) {
      boosterTimer_ = config::kBoosterSpawnInterval;
      const int coinsAndFood = countItems(ItemType::Coin) + countItems(ItemType::XpOrb) +
                               countItems(ItemType::AppleLowRisk) +
                               countItems(ItemType::AppleHighRisk);
      const int boosters = static_cast<int>(items_.size()) - coinsAndFood;
      if (boosters < config::kMaxBoosters) spawnRandomBooster();
    }
  }

  if (rules_.chanceApples) {
    appleTimer_ -= dt;
    if (appleTimer_ <= 0.0f) {
      appleTimer_ = config::kAppleSpawnInterval;
      const int apples =
          countItems(ItemType::AppleLowRisk) + countItems(ItemType::AppleHighRisk);
      if (apples < config::kMaxApples) {
        // Comp mode only uses plain reward apples.
        const bool highRisk = !rules_.rewardChoice && randomChance(0.5f);
        spawnItem(highRisk ? ItemType::AppleHighRisk : ItemType::AppleLowRisk, true,
                  config::kAppleLifetime);
      }
    }
  }

  if (rules_.xpOrbs) {
    xpTimer_ -= dt;
    if (xpTimer_ <= 0.0f) {
      xpTimer_ = config::kXpSpawnInterval;
      if (countItems(ItemType::XpOrb) == 0) {
        spawnItem(ItemType::XpOrb, true, config::kXpLifetime);
      }
    }
  }
}

float Game::hungerFraction() const {
  return std::min(1.0f, hungerTimer_ / config::kHungerLimit);
}

void Game::updateHunger(float dt) {
  if (!rules_.corruptedBlocks) return;
  hungerTimer_ += dt;
  if (hungerTimer_ >= config::kHungerLimit) {
    hungerTimer_ = 0.0f;
    spawnCorruptedBlock();
  }
}

void Game::spawnCorruptedBlock() {
  const int mapCells = map_.width() * map_.height();
  if (map_.count(Cell::Corrupted) >= static_cast<int>(mapCells * config::kCorruptedMaxShare)) {
    return;
  }

  std::vector<Vec2i> cells = freeCells();
  const int floorBefore = map_.count(Cell::Floor);

  for (int attempt = 0; attempt < 20 && !cells.empty(); attempt++) {
    const int pick = randomInt(0, static_cast<int>(cells.size()) - 1);
    const Vec2i cell = cells[pick];
    cells.erase(cells.begin() + pick);

    if (manhattanDistance(cell, snake_.head()) < config::kCorruptedMinHeadDistance) continue;

    // A block must never cut the map in two, or coins could become
    // unreachable. Place it, test, and undo if it splits the floor.
    map_.set(cell, Cell::Corrupted);
    if (map_.reachableFloorCount(snake_.head()) == floorBefore - 1) {
      stats_.corruptedSpawned++;
      announce("A corrupted block appeared. Eat faster!");
      return;
    }
    map_.set(cell, Cell::Floor);
  }
}

void Game::updateShrinkDrain(float dt) {
  if (!effects_.active(EffectType::ShrinkDrain)) return;
  drainTimer_ += dt;
  if (drainTimer_ >= config::kShrinkDrainInterval) {
    drainTimer_ = 0.0f;
    snake_.shrink(1, config::kMinSnakeLength);
  }
}

void Game::updateMapEvents(float dt) {
  if (!rules_.mapEvents) return;

  mapEventTimer_ -= dt;
  if (!mapEventWarned_ && mapEventTimer_ <= config::kMapEventWarning) {
    mapEventWarned_ = true;
    announce("The map is about to shift...");
  }
  if (mapEventTimer_ > 0.0f) return;

  triggerRandomMapEvent();
  mapEventWarned_ = false;
  mapEventTimer_ = static_cast<float>(
      randomInt(config::kMapEventMinDelay, config::kMapEventMaxDelay));
}

// ===========================================================================
// Map changes (PRD 1.2)
// ===========================================================================

void Game::triggerRandomMapEvent() {
  bool done = false;
  switch (randomInt(0, 4)) {
    case 0:
      done = transformMap();
      if (done) announce("Sudden transformation!");
      break;
    case 1:
      done = expandMap();
      if (done) announce("The map grew!");
      break;
    case 2:
      done = shrinkMap();
      if (done) announce("The map shrank!");
      break;
    default:
      break;
  }

  // Rotation always works, so it is also the fallback.
  if (!done) {
    const bool clockwise = randomChance(0.5f);
    rotateMap(clockwise);
    announce(clockwise ? "The map rotated clockwise!" : "The map rotated counterclockwise!");
  }

  // Molting can also be forced on the player (PRD 3.3).
  if (rules_.specialMoves && randomChance(config::kForcedMoltChance)) startMolt(true);
}

// Swaps the map for a different preset shape of the same size.
bool Game::transformMap() {
  const int shapeCount = static_cast<int>(MapShape::Count);
  const int firstShape = randomInt(0, shapeCount - 1);

  for (int i = 0; i < shapeCount; i++) {
    const MapShape shape = static_cast<MapShape>((firstShape + i) % shapeCount);
    GameMap candidate = GameMap::fromShape(shape, map_.width(), map_.height());

    // The ground under the snake always survives the change.
    for (Vec2i segment : snake_.body()) candidate.set(segment, Cell::Floor);

    if (candidate == map_ || !candidate.isFloorConnected()) continue;
    replaceMap(candidate, [](Vec2i cell) { return cell; });
    stats_.mapTransformations++;
    return true;
  }
  return false;
}

void Game::rotateMap(bool clockwise) {
  const GameMap oldMap = map_;
  const Direction newDirection = clockwise ? rotateClockwise(snake_.direction())
                                           : rotateCounterClockwise(snake_.direction());
  replaceMap(oldMap.rotated(clockwise),
             [&oldMap, clockwise](Vec2i cell) { return oldMap.rotatePoint(cell, clockwise); });
  snake_.setDirection(newDirection);
  stats_.mapRotations++;
}

bool Game::expandMap() {
  if (map_.width() + 2 > GameMap::kMaxSize || map_.height() + 2 > GameMap::kMaxSize) {
    return false;
  }
  replaceMap(map_.expanded(), [](Vec2i cell) { return cell + Vec2i{1, 1}; });
  stats_.mapExpansions++;
  return true;
}

bool Game::shrinkMap() {
  const std::vector<Vec2i> snakeCells(snake_.body().begin(), snake_.body().end());
  const GameMap candidate = map_.shrunk(snakeCells);

  const int minFloor = std::max(config::kMinFloorAfterShrink, snake_.length() * 3);
  if (candidate.count(Cell::Floor) < minFloor || !candidate.isFloorConnected()) return false;

  replaceMap(candidate, [](Vec2i cell) { return cell; });
  stats_.mapShrinks++;
  return true;
}

// Installs a new map. `relocate` says where each old cell ends up, so the
// snake and the items move together with the ground they are on.
void Game::replaceMap(const GameMap& newMap, const std::function<Vec2i(Vec2i)>& relocate) {
  snake_.mapPositions(relocate);
  for (Item& item : items_) item.position = relocate(item.position);
  map_ = newMap;

  // Items that are no longer on floor fall off the map.
  auto isOffMap = [this](const Item& item) { return !map_.isWalkable(item.position); };
  items_.erase(std::remove_if(items_.begin(), items_.end(), isOffMap), items_.end());
  removeUnlinkedPortals();
}

// ===========================================================================
// Helpers
// ===========================================================================

// The free floor cell closest to the centre of the map.
Vec2i Game::findSpawnCell() const {
  const Vec2i center = map_.center();
  Vec2i best = center;
  int bestDistance = -1;

  for (int y = 0; y < map_.height(); y++) {
    for (int x = 0; x < map_.width(); x++) {
      const Vec2i cell = {x, y};
      if (!map_.isWalkable(cell) || findItemAt(cell) >= 0) continue;
      const int distance = manhattanDistance(cell, center);
      if (bestDistance < 0 || distance < bestDistance) {
        best = cell;
        bestDistance = distance;
      }
    }
  }
  return best;
}

// The direction with the longest straight run of floor, so a freshly placed
// snake has as much time as possible before its first turn.
Direction Game::pickOpenDirection(Vec2i from) const {
  Direction best = Direction::Right;
  int bestRun = -1;

  for (Direction direction : kAllDirections) {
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

void Game::announce(const std::string& text) {
  announcement_ = text;
  announcementAge_ = 0.0f;
}

bool Game::hasAnnouncement() const {
  return !announcement_.empty() && announcementAge_ < config::kAnnouncementDuration;
}
