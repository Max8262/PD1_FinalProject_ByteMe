// item.h
// Things lying on the map that the snake can pick up (PRD section 2).
#pragma once

#include "core/grid_types.h"

enum class ItemType {
  Coin,            // A Snake Dollar: the basic food, score + growth.
  XpOrb,           // A VIP Point; levelling up improves the betting odds.
  Reward,          // Comp mode only: expand your map or gamble it (PRD 4.1).
  JackpotApple,    // Freeplay: eating one opens the bet menu.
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
