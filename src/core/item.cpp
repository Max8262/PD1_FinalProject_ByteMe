#include "core/item.h"

// On-screen names follow the casino story (Thoughts/All-In Anaconda.md).
const char* itemName(ItemType type) {
  switch (type) {
    case ItemType::Coin:           return "Snake Dollar";
    case ItemType::XpOrb:          return "VIP Point";
    case ItemType::Reward:         return "Reward";
    case ItemType::JackpotApple:   return "Jackpot Apple";
    case ItemType::SpeedUp:        return "Hot Streak";
    case ItemType::SpeedDown:      return "Cold Feet";
    case ItemType::ReverseControl: return "Crooked Dealer";
    case ItemType::HeadInversion:  return "Double Cross";
    case ItemType::Protection:     return "Tarnished Chip";
    case ItemType::Portal:         return "Back Door";
    case ItemType::Magnet:         return "Chip Magnet";
  }
  return "";
}
