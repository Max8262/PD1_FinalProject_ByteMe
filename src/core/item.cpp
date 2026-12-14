// item.cpp
// The on-screen names of the items declared in item.h.
#include "core/item.h"

// Turns an item type into the name shown to the player. The names follow
// the casino story (Thoughts/All-In Anaconda.md).
// `const char*` is a piece of fixed text built into the program.
const char* itemName(ItemType type) {
  switch (type) {
    case ItemType::Coin:           return "Snake Dollar";
    case ItemType::Apple:          return "Apple";
    case ItemType::XpOrb:          return "VIP Point";
    case ItemType::JackpotApple:   return "Jackpot Apple";
    case ItemType::SpeedUp:        return "Hot Streak";
    case ItemType::SpeedDown:      return "Cold Feet";
    case ItemType::ReverseControl: return "Crooked Dealer";
    case ItemType::HeadInversion:  return "Double Cross";
    case ItemType::Protection:     return "Tarnished Chip";
    case ItemType::Portal:         return "Back Door";
    case ItemType::Magnet:         return "Chip Magnet";
  }
  // Never reached: the switch covers every item type. It only stops the
  // compiler from warning about a missing return.
  return "";
}
