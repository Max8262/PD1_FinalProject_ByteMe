#include "core/effects.h"

#include <algorithm>

const char* effectName(EffectType type) {
  switch (type) {
    case EffectType::SpeedUp:        return "Speed up";
    case EffectType::SpeedDown:      return "Speed down";
    case EffectType::ReverseControl: return "Reversed controls";
    case EffectType::Protection:     return "Protection";
    case EffectType::Invincible:     return "Invincible";
    case EffectType::Magnet:         return "Magnet";
    case EffectType::CoinMultiplier: return "Coin multiplier";
    case EffectType::GrowthBoost:    return "Growth boost";
    case EffectType::ShrinkDrain:    return "Shrinking";
    case EffectType::CloudyEye:      return "Cloudy eyes";
    case EffectType::MineImmunity:   return "Block immunity";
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
