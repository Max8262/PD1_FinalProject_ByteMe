// item.h
// Things lying on the map that the snake can pick up (PRD section 2).
// The Game class keeps a list of Item values and decides what each one does
// when it is eaten.

// `#pragma once`: read this header only once per .cpp file.
#pragma once

#include "core/grid_types.h"

// The kinds of item. `enum class` = a type with a fixed list of named
// values, written as ItemType::Coin and so on. The comments give the name
// shown on screen.
enum class ItemType {
  Coin,            // A Snake Dollar: money. It does not make the snake grow.
  Apple,           // A normal apple: grows the snake. 20 of them end a round.
  XpOrb,           // A VIP Point; levelling up improves the betting odds.
  JackpotApple,    // Jackpot Apple. Freeplay: eating one opens the bet menu.
  SpeedUp,         // Hot Streak (PRD 2.1)
  SpeedDown,       // Cold Feet (PRD 2.1)
  ReverseControl,  // Crooked Dealer (PRD 2.2)
  HeadInversion,   // Double Cross (PRD 2.3)
  Protection,      // Tarnished Chip (PRD 2.4)
  Portal,          // Back Door (PRD 2.5), always spawned as a linked pair
  Magnet,          // Chip Magnet (PRD 2.7)
};

// One item on the map.
struct Item {
  ItemType type = ItemType::Coin;
  Vec2i position;
  bool expires = false;   // Coins stay until eaten; boosters time out.
  float lifetime = 0.0f;  // Seconds left, only meaningful when `expires`.
  int linkId = 0;         // Portals with the same id lead to each other.
};

// Number of item types, used as the size of "one counter per item type"
// arrays. The values of an enum are numbered from 0, so the last one plus 1
// is the count. `static_cast<int>(...)` turns the enum value into that
// number. Magnet must stay the last entry of ItemType.
inline constexpr int kItemTypeCount = static_cast<int>(ItemType::Magnet) + 1;

// The item's name as shown on screen, for example "Snake Dollar".
const char* itemName(ItemType type);
