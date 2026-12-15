// theme.h
// <AI assisted>
// The shared colours and font sizes of the UI, in one place. (Colours that
// belong to one thing only, such as each item or roulette pocket, are next to
// the code that draws it.) The drawing code in
// src/ui and src/app uses these names instead of raw numbers, so the look of
// the game can be changed here without hunting through other files.
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include "raylib.h"

// Everything here is inside the namespace `theme`, so other files write
// theme::textColor, theme::titleSize and so on.
namespace theme {

// A raylib Color is {red, green, blue, alpha}, each from 0 to 255. Alpha 255
// means fully solid (not see-through).
//
// `inline const`: `const` means the value never changes. `inline` lets this
// header be included by many .cpp files while the program still has only one
// copy of each colour.

// --- Window ---
inline const Color backgroundColor = {16, 18, 26, 255};
inline const Color panelColor = {28, 32, 44, 255};
inline const Color panelBorderColor = {58, 66, 88, 255};

// --- Text ---
inline const Color textColor = {230, 232, 240, 255};
inline const Color textDimColor = {140, 148, 168, 255};  // Less important text.
inline const Color accentColor = {255, 200, 60, 255};    // Casino gold.
inline const Color goodColor = {110, 220, 130, 255};     // Green for good news.
inline const Color badColor = {240, 90, 90, 255};        // Red for bad news.

// --- Board ---
inline const Color floorLightColor = {44, 50, 68, 255};  // The floor is a checkerboard
inline const Color floorDarkColor = {38, 44, 60, 255};   // of these two colours.
inline const Color editorEmptyCellColor = {30, 34, 46, 255}; // Map maker cells with no floor.

// --- Snake ---
inline const Color snakeHeadColor = {150, 240, 130, 255};
inline const Color snakeEyeColor = {20, 30, 20, 255};
inline const Color shieldColor = {90, 220, 255, 255};  // Outline while a Tarnished Chip protects.

// --- Buttons ---
inline const Color buttonColor = {52, 60, 84, 255};
inline const Color buttonHoverColor = {74, 86, 120, 255};     // The mouse is over the button.
inline const Color buttonDisabledColor = {38, 42, 54, 255};   // The button cannot be clicked.

// --- Font sizes (the height of the text in pixels) ---
// `constexpr` is a constant whose value is known when the program is compiled.
constexpr int titleSize = 64;
constexpr int headingSize = 28;
constexpr int textSize = 20;
constexpr int smallSize = 16;

}  // namespace theme
