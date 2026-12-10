// comp_match.h
// Comp mode (PRD 4.1): the player and a bot each play on one half of a
// diagonally cut map and share a jackpot.
#pragma once

#include <string>

#include "core/game.h"

// What a player does with a reward eaten on their own half.
enum class RewardChoice { ExpandMap, Jackpot };

enum class CompResult { InProgress, PlayerWon, BotWon };

class CompMatch {
 public:
  CompMatch(int width, int height);

  void steerPlayer(Direction pressed);
  void update(float dt);

  // While the player has a reward to decide on, the match is paused.
  bool playerMustChoose() const;
  void choosePlayerReward(RewardChoice choice);

  const Game& playerGame() const { return playerGame_; }
  const Game& botGame() const { return botGame_; }
  int jackpot() const { return jackpot_; }
  int jackpotsWon() const { return jackpotsWon_; }  // By either side.
  int jackpotsMissed() const { return jackpotsMissed_; }
  CompResult result() const { return result_; }
  const std::string& news() const { return news_; }  // Latest jackpot event.

 private:
  void applyChoice(Game& game, RewardChoice choice, const std::string& who);
  void updateResult();

  Game playerGame_;
  Game botGame_;
  int jackpot_ = 0;
  int jackpotsWon_ = 0;
  int jackpotsMissed_ = 0;
  CompResult result_ = CompResult::InProgress;
  std::string news_;
};
