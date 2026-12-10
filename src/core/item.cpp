#include "core/item.h"

const char* itemName(ItemType type) {
  switch (type) {
    case ItemType::Coin:           return "Coin";
    case ItemType::XpOrb:          return "XP orb";
    case ItemType::AppleLowRisk:   return "Low-risk apple";
    case ItemType::AppleHighRisk:  return "High-risk apple";
    case ItemType::SpeedUp:        return "Speed up";
    case ItemType::SpeedDown:      return "Speed down";
    case ItemType::ReverseControl: return "Reverse control";
    case ItemType::HeadInversion:  return "Head inversion";
    case ItemType::Protection:     return "Protection";
    case ItemType::Portal:         return "Portal";
    case ItemType::Magnet:         return "Magnet";
  }
  return "";
}
