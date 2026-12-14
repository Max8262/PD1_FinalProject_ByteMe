// casino_view.h
// Drawing for the two gambling screens: the roulette wheel shown at the end
// of a round, and the slot machine a Jackpot Apple spins. These functions
// only draw; App (src/app) decides when the screens open and what they show.
#pragma once  // Read this header only once per .cpp file.

#include "core/casino.h"
#include "raylib.h"

// The colour used for a pocket of the wheel (and for the matching button).
Color pocketPaint(PocketColor color);

// Draws the wheel: 37 coloured wedges, a hub in the middle and the ball at
// the top. `rotationDegrees` turns the wheel; the pocket that stops under
// the ball is the winner. `shownNumber` is written in the hub (-1 = nothing).
void drawRouletteWheel(Vector2 center, float radius, float rotationDegrees, int shownNumber);

// How far the wheel must be turned so that `pocket` sits under the ball.
float wheelRotationFor(int pocket);

// Draws one reel of the slot machine showing `symbol` (0..3). A reel that
// has not stopped yet is drawn in grey; `highlighted` gives it a green
// border for a winning result.
void drawSlotReel(Rectangle box, int symbol, bool stopped, bool highlighted);

// A big button with a small line of text above a larger one. Returns true
// on the frame it is clicked.
bool drawChoiceCard(Rectangle box, const char* topText, const char* mainText, int mainSize,
                    Color fill);
