#include "core/comp_match.h"

#include "core/bot.h"
#include "core/game_config.h"
#include "core/game_modes.h"
#include "core/random.h"

CompMatch::CompMatch(int width, int height)
    : playerGame_(makeCompSetup(width, height, true, false)),
      botGame_(makeCompSetup(width, height, false, true)) {}

void CompMatch::steerPlayer(Direction pressed) {
  playerGame_.steer(pressed);
}

bool CompMatch::playerMustChoose() const {
  return result_ == CompResult::InProgress &&
         playerGame_.status() == GameStatus::AwaitingRewardChoice;
}

void CompMatch::choosePlayerReward(RewardChoice choice) {
  if (playerMustChoose()) applyChoice(playerGame_, choice, "You");
}

void CompMatch::update(float dt) {
  if (result_ != CompResult::InProgress || playerMustChoose()) return;

  // The bot decides instantly, half of the time going for the jackpot.
  if (botGame_.status() == GameStatus::AwaitingRewardChoice) {
    const RewardChoice choice =
        randomChance(0.5f) ? RewardChoice::Jackpot : RewardChoice::ExpandMap;
    applyChoice(botGame_, choice, "Bot");
  }

  // Only plan a new turn once the previous one has been used. The bot goes
  // for coins and rewards and stays out of pockets it cannot get out of.
  if (!botGame_.snake().hasQueuedTurn()) {
    BotOptions options;
    options.avoidDeadEnds = true;
    botGame_.steer(chooseBotDirection(botGame_, options));
  }

  playerGame_.update(dt);
  botGame_.update(dt);
  updateResult();
}

void CompMatch::applyChoice(Game& game, RewardChoice choice, const std::string& who) {
  if (choice == RewardChoice::ExpandMap && game.expandMap()) {
    news_ = who + " expanded the map";
  } else {
    // The reward goes into the shared pot, then the gamble: win it all or
    // leave it there for whoever gambles next.
    jackpot_ += config::kRewardStake;
    if (randomChance(config::kJackpotWinChance)) {
      news_ = who + " hit the jackpot: +" + std::to_string(jackpot_) + " points!";
      game.addScore(jackpot_);
      jackpot_ = 0;
      jackpotsWon_++;
    } else {
      jackpotsMissed_++;
      news_ = who + " gambled and missed. Jackpot: " + std::to_string(jackpot_);
    }
  }
  game.resumeAfterRewardChoice();
  updateResult();
}

void CompMatch::updateResult() {
  if (result_ != CompResult::InProgress) return;

  // Reaching the goal wins; crashing hands the win to the other side.
  if (playerGame_.status() == GameStatus::Won || botGame_.status() == GameStatus::Lost) {
    result_ = CompResult::PlayerWon;
  } else if (botGame_.status() == GameStatus::Won ||
             playerGame_.status() == GameStatus::Lost) {
    result_ = CompResult::BotWon;
  }
}
