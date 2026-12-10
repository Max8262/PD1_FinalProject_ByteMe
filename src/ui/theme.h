// theme.h
// Every colour and font size the UI uses, in one place.
#pragma once

#include "raylib.h"

namespace theme {

// --- Window ---
inline const Color kBackground = {16, 18, 26, 255};
inline const Color kPanel = {28, 32, 44, 255};
inline const Color kPanelBorder = {58, 66, 88, 255};

// --- Text ---
inline const Color kText = {230, 232, 240, 255};
inline const Color kTextDim = {140, 148, 168, 255};
inline const Color kAccent = {255, 200, 60, 255};  // Casino gold.
inline const Color kGood = {110, 220, 130, 255};
inline const Color kBad = {240, 90, 90, 255};

// --- Board ---
inline const Color kFloorLight = {44, 50, 68, 255};
inline const Color kFloorDark = {38, 44, 60, 255};
inline const Color kWall = {112, 120, 140, 255};
inline const Color kCorrupted = {150, 50, 190, 255};
inline const Color kCorruptedCore = {70, 20, 95, 255};
inline const Color kFog = {70, 74, 84, 255};
inline const Color kEditorEmptyCell = {30, 34, 46, 255};

// --- Snake ---
inline const Color kSnakeHead = {150, 240, 130, 255};
inline const Color kSnakeEye = {20, 30, 20, 255};
inline const Color kShield = {90, 220, 255, 255};

// --- Buttons ---
inline const Color kButton = {52, 60, 84, 255};
inline const Color kButtonHover = {74, 86, 120, 255};
inline const Color kButtonDisabled = {38, 42, 54, 255};

// --- Font sizes ---
constexpr int kTitleSize = 64;
constexpr int kHeadingSize = 28;
constexpr int kTextSize = 20;
constexpr int kSmallSize = 16;

}  // namespace theme
