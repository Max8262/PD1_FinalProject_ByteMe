// random.h
// Thin wrappers around rand() so the rest of the code never touches it directly.
#pragma once

// Seeds rand() from the clock. Call once at program start.
void seedRandom();

// Seeds rand() with a fixed value (used by tests for repeatable runs).
void seedRandom(unsigned int seed);

// Random integer in [low, high], both ends included.
int randomInt(int low, int high);

// Returns true with the given probability (0.0 = never, 1.0 = always).
bool randomChance(float probability);
