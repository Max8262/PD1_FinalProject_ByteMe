// theme.h
// Every colour and font size the UI uses, in one place. The drawing code in
// src/ui and src/app uses these names instead of raw numbers, so the look of
// the game can be changed here without hunting through other files.
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include "raylib.h"

// Everything here is inside the namespace `theme`, so other files write
// theme::kText, theme::kTitleSize and so on.
namespace theme {

// A raylib Color is {red, green, blue, alpha}, each from 0 to 255. Alpha 255
// means fully solid (not see-through).
//
// `inline const`: `const` means the value never changes. `inline` lets this
// header be included by many .cpp files while the program still has only one
// copy of each colour.

// --- Window ---
inline const Color kBackground = {16, 18, 26, 255};
inline const Color kPanel = {28, 32, 44, 255};
inline const Color kPanelBorder = {58, 66, 88, 255};

// --- Text ---
inline const Color kText = {230, 232, 240, 255};
inline const Color kTextDim = {140, 148, 168, 255};  // Less important text.
inline const Color kAccent = {255, 200, 60, 255};    // Casino gold.
inline const Color kGood = {110, 220, 130, 255};     // Green for good news.
inline const Color kBad = {240, 90, 90, 255};        // Red for bad news.

// --- Board ---
inline const Color kFloorLight = {44, 50, 68, 255};  // The floor is a checkerboard
inline const Color kFloorDark = {38, 44, 60, 255};   // of these two colours.
inline const Color kWall = {112, 120, 140, 255};
inline const Color kEditorEmptyCell = {30, 34, 46, 255}; // Map maker cells with no floor.

// --- Snake ---
inline const Color kSnakeHead = {150, 240, 130, 255};
inline const Color kSnakeEye = {20, 30, 20, 255};
inline const Color kShield = {90, 220, 255, 255};  // Outline while a Tarnished Chip protects.

// --- Buttons ---
inline const Color kButton = {52, 60, 84, 255};
inline const Color kButtonHover = {74, 86, 120, 255};     // The mouse is over the button.
inline const Color kButtonDisabled = {38, 42, 54, 255};   // The button cannot be clicked.

// --- Font sizes (the height of the text in pixels) ---
// `constexpr` is a constant whose value is known when the program is compiled.
constexpr int kTitleSize = 64;
constexpr int kHeadingSize = 28;
constexpr int kTextSize = 20;
constexpr int kSmallSize = 16;

}  // namespace theme
