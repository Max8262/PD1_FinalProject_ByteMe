// random.h
// Thin wrappers around rand() so the rest of the code never touches it
// directly. The game uses them to place items, pick boosters, spin the
// roulette wheel and roll the slot machine.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

// Seeds rand() from the clock, so every run of the program is different.
// Call once at program start.
void seedRandom();

// Seeds rand() with a fixed value (used by tests for repeatable runs).
// Two functions may share a name when their parameters differ (overloading).
void seedRandom(unsigned int seed);

// Random integer in [low, high], both ends included.
int randomInt(int low, int high);

// Returns true with the given probability (0.0 = never, 1.0 = always).
bool randomChance(float probability);
