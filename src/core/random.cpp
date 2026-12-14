// random.cpp
// The random helpers declared in random.h, built on the C functions
// srand() and rand().
#include "core/random.h"

#include <cstdlib>  // std::rand, std::srand, RAND_MAX
#include <ctime>    // std::time

// Uses the current time as the seed, so the random numbers differ each run.
void seedRandom() {
  // time() returns the seconds since 1970. `static_cast<unsigned int>(...)`
  // converts that value to the type srand() expects.
  std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

// Uses a seed chosen by the caller: the same seed always gives the same
// sequence of random numbers, which makes test runs repeatable.
void seedRandom(unsigned int seed) {
  std::srand(seed);
}

// Random whole number from low to high, both included.
int randomInt(int low, int high) {
  // An empty or backwards range has only one sensible answer.
  if (high <= low) return low;

  // rand() % count gives 0 .. count-1; adding low shifts it into the range.
  return low + std::rand() % (high - low + 1);
}

// Returns true `probability` of the time (0.25 = one call in four).
bool randomChance(float probability) {
  // rand() / (RAND_MAX + 1) is a uniform value in [0, 1).
  const float roll = static_cast<float>(std::rand()) / (static_cast<float>(RAND_MAX) + 1.0f);
  return roll < probability;
}
