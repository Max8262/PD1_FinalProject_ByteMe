#include "core/random.h"

#include <cstdlib>
#include <ctime>

void seedRandom() {
  std::srand(static_cast<unsigned int>(std::time(nullptr)));
}

void seedRandom(unsigned int seed) {
  std::srand(seed);
}

int randomInt(int low, int high) {
  if (high <= low) return low;
  return low + std::rand() % (high - low + 1);
}

bool randomChance(float probability) {
  // rand() / (RAND_MAX + 1) is a uniform value in [0, 1).
  const float roll = static_cast<float>(std::rand()) / (static_cast<float>(RAND_MAX) + 1.0f);
  return roll < probability;
}
