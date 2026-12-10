// item.h
// Things lying on the map that the snake can pick up (PRD section 2).
#pragma once

#include "core/grid_types.h"

enum class ItemType {
  Coin,            // The basic food: score + growth (PRD 2.9).
  XpOrb,           // Experience; levelling up improves gambling odds.
  AppleLowRisk,    // Chance Apple with an ordinary reward (PRD 4.2).
  AppleHighRisk,   // Chance Apple: better reward or a penalty (PRD 4.2).
  SpeedUp,         // PRD 2.1
  SpeedDown,       // PRD 2.1
  ReverseControl,  // PRD 2.2
  HeadInversion,   // PRD 2.3
  Protection,      // PRD 2.4
  Portal,          // PRD 2.5 (always spawned as a linked pair)
  Magnet,          // PRD 2.7
};

struct Item {
  ItemType type = ItemType::Coin;
  Vec2i position;
  bool expires = false;   // Coins stay until eaten; boosters time out.
  float lifetime = 0.0f;  // Seconds left, only meaningful when `expires`.
  int linkId = 0;         // Portals with the same id lead to each other.
};

// Number of item types. Magnet must stay the last entry of ItemType.
inline constexpr int kItemTypeCount = static_cast<int>(ItemType::Magnet) + 1;

const char* itemName(ItemType type);
