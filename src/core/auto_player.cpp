#include "core/auto_player.h"

#include "core/random.h"

namespace {

// Chance per frame of pressing the Shed Skin key (about once every 2 seconds
// at 60 frames per second; the game's cooldown does the real pacing).
const float kMoltChancePerFrame = 0.01f;

// True while a crash cannot end the game (with a second to spare).
bool isCrashSafe(const Game& game) {
  const EffectTimers& effects = game.effects();
  return effects.remaining(EffectType::Protection) > 1.0f ||
         effects.remaining(EffectType::Invincible) > 1.0f;
}

}  // namespace

AutoPlayer::AutoPlayer(bool daredevil) : daredevil_(daredevil) {
  options_.seekAllItems = true;   // Grab boosters too, not only coins.
  options_.avoidDeadEnds = true;  // Stay out of pockets it cannot leave.
}

bool AutoPlayer::chooseKey(const Game& game, Direction& outKey) const {
  if (game.snake().hasQueuedTurn()) return false;     // Last key not used yet.
  if (daredevil_ && isCrashSafe(game)) return false;  // Let it hit something.

  outKey = chooseBotDirection(game, options_);
  // With reversed controls a player has to press the opposite key.
  if (game.effects().active(EffectType::ReverseControl)) outKey = opposite(outKey);
  return true;
}

BetTier AutoPlayer::chooseBet() const {
  const int roll = randomInt(1, 100);
  if (roll <= 60) return BetTier::Safe;
  if (roll <= 90) return BetTier::HighRoller;
  return BetTier::AllIn;
}

void AutoPlayer::playMoves(Game& game) const {
  Direction key;
  if (chooseKey(game, key)) game.steer(key);
  if (randomChance(kMoltChancePerFrame)) game.triggerMolt();
}

void AutoPlayer::play(Game& game) const {
  if (game.status() == GameStatus::AwaitingBet) {
    game.placeBet(chooseBet());
    return;
  }
  playMoves(game);
}
