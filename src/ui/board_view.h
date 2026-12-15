// board_view.h
// <AI assisted>
// Draws the playfield: map cells, items, the snake, the coloured frame shown
// while effects run and the big message text. The game
// logic (src/core) only stores grid positions; the functions here turn them
// into pixels. The map maker reuses some of them to draw its canvas.
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include "core/game.h"
#include "raylib.h"

// Where a map sits on screen: the size of one cell and the top-left corner,
// all in pixels.
struct BoardLayout {
  int cellSize = 0;
  int originX = 0;
  int originY = 0;
};

// Fits the map into `area`, as large as possible and centred.
// `const GameMap&` passes the map by reference: it is read without being
// copied, and `const` promises it is not changed.
BoardLayout computeBoardLayout(const GameMap& map, Rectangle area);

// The on-screen square of one grid cell.
Rectangle cellRectangle(const BoardLayout& layout, Vec2i cell);

// Finds the grid cell under a screen point. False if it is outside the map.
// The cell is written into `outCell`, which is a reference to the caller's
// variable (no `const`, so the function can change it).
bool cellAtPoint(const BoardLayout& layout, const GameMap& map, Vector2 point, Vec2i& outCell);

// Draws only the map's cells (also used by the map maker).
void drawMapCells(const GameMap& map, const BoardLayout& layout);

// Draws one item icon inside `cell` (also used by the intro page).
void drawItemIcon(ItemType type, Rectangle cell);

// The colour that stands for an effect: on the frame round the board and on
// its countdown bar in the side panel. It matches the item that gives it.
Color effectColor(EffectType type);

// Draws a whole game inside `area`.
void drawBoard(const Game& game, Rectangle area);
