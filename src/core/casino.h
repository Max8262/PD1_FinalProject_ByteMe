// casino.h
// The gambling rules from the design doc (Thoughts/All-In Anaconda.md):
// what a Snake Dollar is worth, the Coin Value ladder, and the three bets.
// Everything that decides the odds of the game lives here.
#pragma once

// --- Coin Value ladder -----------------------------------------------------
// Bets move the player up and down six rungs: x1, x1.5, x2, x3, x5, x8.
// Rungs are numbered 0..5 in code.
inline constexpr int kCoinValueRungs = 6;

float coinValueMultiplier(int rung);

// Which tenth of the Debt the score is in (0..9). Coins are worth 10% more
// in every tier.
int debtTier(int score);

// Snake Dollars one coin pays: base worth for the Debt tier, times the
// Coin Value of the rung.
int coinWorth(int score, int rung);

// --- Bets ------------------------------------------------------------------
// Eating a Jackpot Apple lets the player place one of these.
enum class BetTier { Safe, HighRoller, AllIn };
inline constexpr int kBetTierCount = 3;

const char* betTierName(BetTier tier);

// Rungs gained on a win and lost on a Bad Beat.
int betRungs(BetTier tier);

// Chance to win. Every VIP level above the first adds a little, up to a cap.
float betWinChance(BetTier tier, int vipLevel);

// Rolls the dice. True = the bet was won.
bool drawBet(BetTier tier, int vipLevel);
