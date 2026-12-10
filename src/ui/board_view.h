// board_view.h
// Draws the playfield: map cells, items, the snake and the fog.
#pragma once

#include "core/game.h"
#include "raylib.h"

// Where a map sits on screen: the size of one cell and the top-left corner.
struct BoardLayout {
  int cellSize = 0;
  int originX = 0;
  int originY = 0;
};

// Fits the map into `area`, as large as possible and centred.
BoardLayout computeBoardLayout(const GameMap& map, Rectangle area);

// The on-screen square of one grid cell.
Rectangle cellRectangle(const BoardLayout& layout, Vec2i cell);

// Finds the grid cell under a screen point. False if it is outside the map.
bool cellAtPoint(const BoardLayout& layout, const GameMap& map, Vector2 point, Vec2i& outCell);

// Draws only the map's cells (also used by the map maker).
void drawMapCells(const GameMap& map, const BoardLayout& layout);

// Draws one item icon inside `cell` (also used by the HUD legend).
void drawItemIcon(ItemType type, Rectangle cell);

// Draws a whole game inside `area`.
void drawBoard(const Game& game, Rectangle area);
