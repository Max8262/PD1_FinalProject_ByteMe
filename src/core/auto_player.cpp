// auto_player.cpp
// The test bot declared in auto_player.h. It asks bot.cpp where to go and
// then "presses" the same controls a player has: steer and gamble.
#include "core/auto_player.h"

#include "core/random.h"

// Everything inside `namespace { }` can only be seen by this file.
namespace {

// True while a crash cannot end the game (with a second to spare).
bool isCrashSafe(const Game& game) {
  // `const EffectTimers&` is a read-only reference to the game's timers.
  const EffectTimers& effects = game.effects();

  // Either safety net is enough, as long as it lasts more than one second.
  return effects.remaining(EffectType::Protection) > 1.0f ||
         effects.remaining(EffectType::Invincible) > 1.0f;
}

}  // namespace

// Sets the bot up. `: daredevil_(daredevil)` is a member initializer list:
// it stores the parameter in the member variable.
AutoPlayer::AutoPlayer(bool daredevil) : daredevil_(daredevil) {
  options_.seekAllItems = true;   // Grab boosters too, not only coins.
  options_.avoidDeadEnds = true;  // Stay out of pockets it cannot leave.
}

// Decides which direction key to press this frame, if any.
bool AutoPlayer::chooseKey(const Game& game, Direction& outKey) const {
  if (game.snake().hasQueuedTurn()) return false;     // Last key not used yet.
  if (daredevil_ && isCrashSafe(game)) return false;  // Let it hit something.

  // Ask the path-finding which way the snake should go on the map.
  outKey = chooseBotDirection(game, options_);

  // With reversed controls a player has to press the opposite key.
  if (game.effects().active(EffectType::ReverseControl)) outKey = opposite(outKey);
  return true;
}

// Picks what to do at the end of a round: 50% Keep, 22% Red, 23% Black,
// 5% Green.
RoundChoice AutoPlayer::chooseRound() const {
  const int roll = randomInt(1, 100);
  if (roll <= 50) return RoundChoice::Keep;
  if (roll <= 72) return RoundChoice::Red;
  if (roll <= 95) return RoundChoice::Black;
  return RoundChoice::Green;
}

// Picks what to spin the slot machine for: coin value four times out of five.
SlotTarget AutoPlayer::chooseSlotTarget() const {
  if (randomInt(1, 5) <= 4) return SlotTarget::CoinValue;
  return SlotTarget::Percentage;
}

// Plays one frame while the snake is moving.
void AutoPlayer::playMoves(Game& game) const {
  // Steer, but only when chooseKey() says there is a key to press (it
  // fills in `key` in that case).
  Direction key;
  if (chooseKey(game, key)) game.steer(key);

}

// Plays one frame of a whole game, gambling screens included (used by the
// playtest).
void AutoPlayer::play(Game& game) const {
  // A gambling screen is open: answer it and do nothing else this frame.
  if (game.status() == GameStatus::AwaitingRoundChoice) {
    game.chooseRound(chooseRound());
    return;
  }
  if (game.status() == GameStatus::AwaitingSlotChoice) {
    game.spinSlot(chooseSlotTarget());
    return;
  }
  playMoves(game);
}
