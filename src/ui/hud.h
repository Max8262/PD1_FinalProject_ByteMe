// hud.h
// <AI assisted>
// The two side panels shown left and right of the board during a game: the
// Debt, the current round, what a coin pays and the running effects. (HUD is short for
// "heads-up display".)
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include "core/game.h"
#include "raylib.h"

// Draws the side panels for a game: money in `leftPanel`, the snake in
// `rightPanel`. `const Game&` passes the game by
// reference: it is read without being copied and cannot be changed here.
void drawGameHud(const Game& game, Rectangle leftPanel, Rectangle rightPanel);
