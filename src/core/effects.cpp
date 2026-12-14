#include "core/effects.h"

#include <algorithm>

const char* effectName(EffectType type) {
  switch (type) {
    case EffectType::SpeedUp:        return "Hot Streak";
    case EffectType::SpeedDown:      return "Cold Feet";
    case EffectType::ReverseControl: return "Crooked Dealer";
    case EffectType::Protection:     return "Tarnished Chip";
    case EffectType::Invincible:     return "Ace in the Coil";
    case EffectType::Magnet:         return "Chip Magnet";
    case EffectType::CloudyEye:      return "Blind Bet";
    case EffectType::MineImmunity:   return "Fresh Skin";
    case EffectType::Count:          break;
  }
  return "";
}

void EffectTimers::start(EffectType type, float seconds) {
  float& timer = remaining_[static_cast<int>(type)];
  timer = std::max(timer, seconds);
}

void EffectTimers::clear(EffectType type) {
  remaining_[static_cast<int>(type)] = 0.0f;
}

float EffectTimers::remaining(EffectType type) const {
  return remaining_[static_cast<int>(type)];
}

void EffectTimers::update(float dt) {
  for (float& timer : remaining_) timer = std::max(0.0f, timer - dt);
}
