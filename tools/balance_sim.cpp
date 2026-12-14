// balance_sim.cpp
// A model of the PROPOSED betting system, used to pick its numbers before
// it is built into the game. It plays thousands of simulated runs and
// reports how long they take to bank 1,000,000.
//
// The system: money is collected in rounds of 20 coins. At the end of a
// round the player Keeps it or bets it on a roulette wheel. A Jackpot Apple
// spins a slot machine that can only help: it raises the next round's coin
// value.
//
// Nothing is drawn and no snake moves. A "run" here is only arithmetic:
// random waiting times between coins, random crashes and random bets. Doing
// that thousands of times and looking at the spread of results is called a
// Monte Carlo simulation.
//
// Run:            make balance              (22-minute target)
// Other target:   make balance MINUTES=30
//
// This file stands alone; it uses none of the game's code.
#include <algorithm>  // std::sort, std::max
#include <cmath>      // std::exp, std::pow, std::round, std::fabs
#include <cstdio>     // std::printf
#include <cstdlib>    // std::atof
#include <random>     // std::mt19937 and the distributions
#include <vector>

// --- Fixed parts of the design ---
const double kDebt = 1000000.0;
const int kCoinsPerRound = 20;
const int kCoinsPerApple = 30;      // A Jackpot Apple appears this often.
const double kPairBoost = 1.5;      // Slot machine: two matching symbols.
const double kTripleBoost = 3.0;    // Slot machine: three matching symbols.
const double kColorChance = 18.0 / 37.0;  // Red or Black on a 37-pocket wheel.
const double kGreenChance = 1.0 / 37.0;   // The single green 0.

// --- The numbers being tuned ---
struct Settings {
  double coinWorth;    // What a coin pays at the start of a run.
  double colorPayout;  // Red or Black multiplies the round's money by this.
  double greenPayout;  // Green 0 multiplies it by this.
};

// --- Who is playing ---
// Coin rates are the design doc's. Crash rates are a guess.
struct Player {
  const char* name;
  double coinsPerSecond;
  double crashesPerMinute;
  double keepShare;   // How often they Keep at the end of a round...
  double colorShare;  // ...or bet a colour. The rest of the time: green.
};

// The random number generator. std::mt19937 produces a long stream of
// random-looking whole numbers. Starting it from a fixed number (the seed)
// gives the same stream every time, so the program prints the same report on
// every run.
std::mt19937 rng(20261214);

// Returns a random number between 0 and 1. Comparing it with a chance, as in
// `roll() < 0.25`, is true 25% of the time.
// A "distribution" turns the generator's raw numbers into numbers with a
// chosen shape; "uniform" means every value in the range is equally likely.
double roll() {
  std::uniform_real_distribution<double> zeroToOne(0.0, 1.0);
  return zeroToOne(rng);
}

// Plays one run. Returns the minutes it took to bank the Debt.
// `const Settings& s` means we read the caller's settings without copying
// them and promise not to change them.
double playRun(const Settings& s, const Player& p) {
  // No two people play alike: vary each run's speed by about 15%.
  // A normal distribution is the bell curve: mostly close to 1.0, sometimes
  // further away. std::max stops the speed from dropping below half.
  std::normal_distribution<double> speedSpread(1.0, 0.15);
  const double speed = std::max(0.5, speedSpread(rng));

  // The wait until the next coin. An exponential distribution gives random
  // waiting times for something that happens at a steady average rate:
  // usually short waits, now and then a long one.
  std::exponential_distribution<double> secondsToNextCoin(p.coinsPerSecond * speed);

  double seconds = 0.0;
  double banked = 0.0;         // Money that is safe and counts towards the Debt.
  double nextCoinValue = 1.0;  // Set by the slot machine for the coming round.
  int coinsEaten = 0;

  // One pass of this loop is one round of 20 coins.
  while (banked < kDebt) {
    // Use up the slot machine's boost (if any) for this round only.
    const double coinValue = nextCoinValue;
    nextCoinValue = 1.0;
    double roundMoney = 0.0;

    for (int i = 0; i < kCoinsPerRound; i++) {
      // Time passes until the next coin is eaten.
      const double gap = secondsToNextCoin(rng);
      seconds += gap;

      // A crash on the way to this coin wipes the round's unbanked money.
      // The longer the gap, the more likely a crash happened during it; the
      // formula gives the chance of at least one crash in `gap` seconds.
      const double crashChance = 1.0 - std::exp(-p.crashesPerMinute / 60.0 * gap);
      if (roll() < crashChance) roundMoney = 0.0;

      // Coins pay 10% more for every 100,000 already banked.
      // static_cast<int> drops the fraction, so 250,000 banked is tier 2,
      // and std::pow(1.1, tier) is 1.1 multiplied by itself `tier` times.
      const int tier = static_cast<int>(banked / 100000.0);
      roundMoney += s.coinWorth * std::pow(1.1, tier) * coinValue;

      // Jackpot Apple: every 30th coin spins three reels of four symbols.
      // `rng() % 4` is a random symbol 0..3. No match changes nothing.
      coinsEaten++;
      if (coinsEaten % kCoinsPerApple == 0) {
        const int a = rng() % 4;
        const int b = rng() % 4;
        const int c = rng() % 4;
        if (a == b && b == c) nextCoinValue = kTripleBoost;
        else if (a == b || b == c || a == c) nextCoinValue = kPairBoost;
      }
    }

    // End of the round: Keep, or bet it all on the wheel. One roll picks
    // what this player does, using their shares. A bet needs a second roll to
    // see if it wins; a lost bet banks nothing.
    const double choice = roll();
    if (choice < p.keepShare) {
      banked += roundMoney;
    } else if (choice < p.keepShare + p.colorShare) {
      if (roll() < kColorChance) banked += roundMoney * s.colorPayout;
    } else {
      if (roll() < kGreenChance) banked += roundMoney * s.greenPayout;
    }
  }
  return seconds / 60.0;
}

// Plays many runs and returns how long each took, sorted from fastest to
// slowest. Sorted, the middle entry is the median and the entry a tenth of
// the way in is the "fast 10%" mark.
std::vector<double> playMany(const Settings& s, const Player& p, int runs) {
  // A std::vector is a list whose size is chosen while the program runs.
  std::vector<double> minutes(runs);
  // `double& m` is a reference to each slot in turn, so assigning to m
  // stores the result in the list.
  for (double& m : minutes) m = playRun(s, p);
  std::sort(minutes.begin(), minutes.end());
  return minutes;
}

// The typical run length: the middle one of `runs` sorted runs.
// `int runs = 4000` is a default: callers that leave it out get 4000.
double median(const Settings& s, const Player& p, int runs = 4000) {
  const std::vector<double> minutes = playMany(s, p, runs);
  return minutes[runs / 2];
}

// Finds the coin worth that gives `p` the target median. A higher worth
// always means a shorter run, so halving the search range closes in on it.
// `Settings s` has no `&`: this is a private copy, so trying out coin worths
// does not change the caller's settings.
double tuneCoinWorth(Settings s, const Player& p, double targetMinutes) {
  double low = 100.0;
  double high = 50000.0;
  for (int step = 0; step < 16; step++) {
    // Try the middle of the range. Runs too long: the answer is higher.
    // Otherwise it is lower (or this is it).
    s.coinWorth = (low + high) / 2.0;
    if (median(s, p, 2500) > targetMinutes) low = s.coinWorth;
    else high = s.coinWorth;
  }
  // Take the middle of what is left, rounded to the nearest 10. Dividing by
  // 20 gives the middle divided by 10; round that and multiply by 10 again.
  return std::round((low + high) / 20.0) * 10.0;
}

// Prints one line of the final table for one kind of player: the run length
// that the fastest 10% beat, the median, and the one the slowest 10% exceed.
void printRow(const Settings& s, const Player& p) {
  const int runs = 6000;
  const std::vector<double> minutes = playMany(s, p, runs);
  // printf format codes: %-18s is text padded to 18 characters and aligned
  // left; %8.1f is a decimal number 8 characters wide with 1 digit after
  // the point.
  std::printf("  %-18s %8.1f %8.1f %8.1f\n", p.name, minutes[runs / 10], minutes[runs / 2],
              minutes[runs * 9 / 10]);
}

// The program starts here. `argc` is how many words were typed on the command
// line (the program's name counts as the first) and `argv` holds those words
// as text.
int main(int argc, char** argv) {
  // The target run length in minutes; 22 unless a number was given.
  // std::atof turns text into a decimal number.
  double targetMinutes = 22.0;
  if (argc > 1) targetMinutes = std::atof(argv[1]);

  // The kinds of player to simulate. Each line fills in a Player struct in
  // the order its fields are declared.
  //                     name               coins/s  crashes/min  keep  colour
  const Player mixed  = {"Mixed play",        0.30,    0.25,      0.50, 0.45};
  const Player keeper = {"Always Keep",       0.30,    0.25,      1.00, 0.00};
  const Player bettor = {"Always Red/Black",  0.30,    0.25,      0.00, 1.00};
  const Player greedy = {"Always Green 0",    0.30,    0.25,      0.00, 0.00};
  const Player weak   = {"Weak player",       0.20,    0.50,      0.50, 0.45};
  const Player strong = {"Strong player",     0.40,    0.10,      0.50, 0.45};

  // %.0f prints a decimal number with no digits after the point.
  std::printf("Target: an average player banks 1,000,000 in about %.0f minutes.\n", targetMinutes);

  // 1. Try each colour payout. Betting should be worth it, but playing safe
  //    should not be hopeless: aim for betting to save a seventh of the run.
  std::printf("\nCOLOUR PAYOUT SEARCH  (median minutes)\n");
  std::printf("  %-8s %10s %8s %10s %14s\n", "payout", "coin worth", "Keep", "Red/Black",
              "betting saves");
  const double wantedSaving = targetMinutes / 7.0;
  const double payouts[] = {2.0, 2.1, 2.2, 2.3, 2.4, 2.5, 2.75, 3.0};
  Settings best = {0.0, 0.0, 0.0};
  double bestMiss = 1e9;  // 1e9 is 1,000,000,000: any real result beats it.
  for (double payout : payouts) {
    // For this payout, find the coin worth that puts mixed play on target.
    Settings s = {0.0, payout, 18.0 * payout};  // Green as fair as a colour.
    s.coinWorth = tuneCoinWorth(s, mixed, targetMinutes);

    // Then see how long always keeping and always betting take with it.
    const double keep = median(s, keeper);
    const double bet = median(s, bettor);
    std::printf("  x%-7.2f %10.0f %8.1f %10.1f %10.1f min\n", payout, s.coinWorth, keep, bet,
                keep - bet);

    // Remember the payout whose saving is closest to the one we want.
    // std::fabs removes the minus sign, giving the distance from the target.
    const double miss = std::fabs((keep - bet) - wantedSaving);
    if (miss < bestMiss) {
      bestMiss = miss;
      best = s;
    }
  }

  // 2. The best settings in full.
  std::printf("\nRECOMMENDED\n");
  std::printf("  Coin worth %.0f, Red/Black pays x%.2f, Green 0 pays x%.1f\n", best.coinWorth,
              best.colorPayout, best.greenPayout);
  std::printf(
      "  (rounds of %d coins, Jackpot Apple every %d coins, slot pair x%.1f, triple x%.1f)\n\n",
      kCoinsPerRound, kCoinsPerApple, kPairBoost, kTripleBoost);

  // One row per kind of player, using the recommended settings.
  std::printf("  %-18s %8s %8s %8s\n", "minutes", "fast 10%", "median", "slow 10%");
  const Player players[] = {mixed, keeper, bettor, greedy, weak, strong};
  for (const Player& p : players) printRow(best, p);
  return 0;
}
