// hud.h
// The side panel shown next to the board during a game: score or coins left,
// running effects, the item legend and the controls. (HUD is short for
// "heads-up display".)
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include "core/game.h"
#include "raylib.h"

// Draws the side panel for a game (Freeplay or Parkour) inside `panel`.
// `title` is the heading at the top. `const Game&` passes the game by
// reference: it is read without being copied and cannot be changed here.
void drawGameHud(const Game& game, Rectangle panel, const char* title);
