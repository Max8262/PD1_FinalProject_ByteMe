// hud.h
// The side panels that show score, effects, the item legend and controls.
#pragma once

#include "core/comp_match.h"
#include "core/game.h"
#include "raylib.h"

// Side panel for a single-player game (Freeplay or Parkour).
void drawGameHud(const Game& game, Rectangle panel, const char* title);

// Side panel for a Comp match.
void drawCompHud(const CompMatch& match, Rectangle panel);
