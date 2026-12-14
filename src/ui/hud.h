// hud.h
// The side panels that show score, effects, the item legend and controls.
#pragma once

#include "core/game.h"
#include "raylib.h"

// Side panel for a game (Freeplay or Parkour).
void drawGameHud(const Game& game, Rectangle panel, const char* title);
