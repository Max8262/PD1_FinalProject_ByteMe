// effects.cpp
// The effect names and the countdown timers declared in effects.h.
#include "core/effects.h"

#include <algorithm>  // std::max

// Turns an effect type into the name shown on screen. The names follow the
// casino story, like the item names in item.cpp.
const char* effectName(EffectType type) {
  switch (type) {
    case EffectType::SpeedUp:        return "Hot Streak";
    case EffectType::SpeedDown:      return "Cold Feet";
    case EffectType::ReverseControl: return "Crooked Dealer";
    case EffectType::Protection:     return "Tarnished Chip";
    case EffectType::Invincible:     return "Ace in the Coil";
    case EffectType::Magnet:         return "Chip Magnet";
    case EffectType::Count:          break;  // Not a real effect.
  }
  return "";
}

// Starts an effect. Picking up the same booster again never shortens it:
// the timer keeps whichever is longer, the time left or the new duration.
void EffectTimers::start(EffectType type, float seconds) {
  // `static_cast<int>(type)` turns the effect into its number, which is its
  // place in the array. `float&` makes `timer` another name for that array
  // entry, so changing `timer` changes the entry itself.
  float& timer = remaining_[static_cast<int>(type)];
  timer = std::max(timer, seconds);
}

// Stops an effect by setting its time left to zero.
void EffectTimers::clear(EffectType type) {
  remaining_[static_cast<int>(type)] = 0.0f;
}

// Seconds left on an effect, for the on-screen countdown.
float EffectTimers::remaining(EffectType type) const {
  return remaining_[static_cast<int>(type)];
}

// Called every frame with the time that passed since the last frame.
void EffectTimers::update(float dt) {
  // Range-based for over the array. The `&` lets the loop change each timer
  // in place. std::max stops a timer from going below zero.
  for (float& timer : remaining_) {
    timer = std::max(0.0f, timer - dt);
  }
}
