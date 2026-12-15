// map_editor.cpp
// <AI assisted>
// The map maker screen. The canvas on the left is painted with the mouse;
// the panel on the right has the size boxes, the buttons and a status line.
#include "ui/map_editor.h"

#include <algorithm>

#include "raylib.h"
#include "ui/board_view.h"
#include "ui/theme.h"

// Everything inside `namespace { }` can only be seen by this file.
namespace {

// A raylib Rectangle is {x, y, width, height}; x and y are the top-left corner.
// The screen is split the same way as the game screen: board left, panel right.
const Rectangle canvasArea = {20, 20, 680, 680};
const Rectangle sidePanel = {720, 20, 540, 680};
const int minPlayableCells = 20;  // A map needs at least this many floor cells.

}  // namespace

// Copies the starting map and puts its size into the two input boxes.
MapEditor::MapEditor(const GameMap& initialMap)
    : map_(initialMap), widthField_(initialMap.width()), heightField_(initialMap.height()) {}

// A map can be played when it has enough floor and every floor cell can be
// reached from every other one (no separate islands).
bool MapEditor::isPlayable(const GameMap& map) {
  return map.count(Cell::Floor) >= minPlayableCells && map.isFloorConnected();
}

// Reads a size box, keeping the value inside the allowed map sizes.
// std::clamp returns the value itself, or the nearest limit if it is outside.
int MapEditor::clampedFieldSize(const NumberField& field) const {
  return std::clamp(field.value(), GameMap::minSize, GameMap::maxSize);
}

// Free draw: left mouse button paints floor, right button erases.
void MapEditor::paintWithMouse() {
  // IsMouseButtonDown stays true for as long as the button is held, so the
  // player can drag to paint. (IsMouseButtonPressed is true for one frame only.)
  const bool painting = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  const bool erasing = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);

  // The click on the menu's "Map Maker" button is still held when this
  // screen opens. Painting only starts once the mouse has been let go, so
  // that click does not draw on the canvas.
  if (!readyToPaint_) {
    if (!painting && !erasing) readyToPaint_ = true;
    return;
  }
  if (!painting && !erasing) return;

  // Find the cell under the mouse. cellAtPoint fills in `cell` and returns
  // false when the mouse is not over the canvas.
  const BoardLayout layout = computeBoardLayout(map_, canvasArea);
  Vec2i cell;
  if (cellAtPoint(layout, map_, GetMousePosition(), cell)) {
    // If both buttons are held, painting wins.
    if (painting) {
      map_.set(cell, Cell::Floor);
    } else {
      map_.set(cell, Cell::Void);
    }
  }
}

// Draws the canvas: a grid of empty cells with the drawn floor on top.
void MapEditor::drawCanvas() const {
  const BoardLayout layout = computeBoardLayout(map_, canvasArea);

  // Show every cell of the canvas, so the user can see where they can draw.
  // The 1 pixel outline in the background colour makes the grid lines.
  for (int y = 0; y < map_.height(); y++) {
    for (int x = 0; x < map_.width(); x++) {
      const Rectangle cell = cellRectangle(layout, {x, y});
      DrawRectangleRec(cell, theme::editorEmptyCellColor);
      DrawRectangleLinesEx(cell, 1.0f, theme::backgroundColor);
    }
  }

  // The same function the game uses, so the map looks as it will in play.
  drawMapCells(map_, layout);
}

// One frame of the map maker: handle the mouse, draw everything, and report
// whether the player wants to leave.
MapEditor::Action MapEditor::updateAndDraw() {
  Action action = Action::None;

  paintWithMouse();
  drawCanvas();
  drawPanel(sidePanel);

  // The panel is filled from the top down. `y` is where the next row goes;
  // it is moved down after each row. Positions are float because Rectangle
  // uses float; DrawText wants whole pixels, hence the static_cast<int>.
  const float left = sidePanel.x + 20;
  float y = sidePanel.y + 20;
  const int textX = static_cast<int>(left);

  DrawText("Map Maker", textX, static_cast<int>(y), theme::headingSize, theme::accentColor);
  y += 44;
  DrawText("Left mouse: draw floor      Right mouse: erase", textX, static_cast<int>(y),
           theme::smallSize, theme::textDimColor);
  y += 40;

  // --- N x M grid ---
  // Two labels, each with a number box to its right. The labels are drawn
  // 10 pixels lower so they line up with the text inside the boxes.
  DrawText("Width (N)", textX, static_cast<int>(y) + 10, theme::textSize, theme::textColor);
  widthField_.updateAndDraw({left + 130, y, 70, 40});
  DrawText("Height (M)", textX + 230, static_cast<int>(y) + 10, theme::textSize, theme::textColor);
  heightField_.updateAndDraw({left + 370, y, 70, 40});
  y += 46;

  // TextFormat works like printf: each %d is replaced by the next number.
  DrawText(TextFormat("Sizes from %d to %d", GameMap::minSize, GameMap::maxSize), textX,
           static_cast<int>(y), theme::smallSize, theme::textDimColor);
  y += 30;

  // The buttons are "immediate mode": drawButton draws the button and returns
  // true if it was clicked this frame, so each `if` is the click handler.
  if (drawButton({left, y, 240, 44}, "Make N x M grid")) {
    // Replace the canvas with a full rectangle of the typed size. The boxes
    // are updated too, in case a typed number was outside the limits.
    const int width = clampedFieldSize(widthField_);
    const int height = clampedFieldSize(heightField_);
    map_ = GameMap::fromShape(MapShape::Rectangle, width, height);
    widthField_.setValue(width);
    heightField_.setValue(height);
  }

  // --- Preset shapes: each press shows the next one ---
  if (drawButton({left + 260, y, 240, 44}, "Next shape")) {
    // MapShape::Count is the number of shapes. `%` is the remainder, so
    // after the last shape the index wraps round to 0.
    const int presetCount = static_cast<int>(MapShape::Count);
    presetIndex_ = (presetIndex_ + 1) % presetCount;

    // Turn the index back into a shape and redraw the canvas at its current size.
    const MapShape shape = static_cast<MapShape>(presetIndex_);
    map_ = GameMap::fromShape(shape, map_.width(), map_.height());
  }
  y += 60;

  if (drawButton({left, y, 240, 44}, "Clear canvas")) {
    // A new map of the same size with every cell empty.
    map_ = GameMap(map_.width(), map_.height(), Cell::Void);
  }
  y += 80;

  // --- Status: the canvas size, and whether the map can be played ---
  const bool playable = isPlayable(map_);
  DrawText(TextFormat("Canvas: %d x %d     Floor cells: %d", map_.width(), map_.height(),
                      map_.count(Cell::Floor)),
           textX, static_cast<int>(y), theme::textSize, theme::textColor);
  y += 30;
  if (playable) {
    DrawText("This map is ready to play.", textX, static_cast<int>(y), theme::textSize,
             theme::goodColor);
  } else {
    DrawText("Draw at least 20 floor cells, all connected.", textX, static_cast<int>(y),
             theme::textSize, theme::badColor);
  }

  // --- Leave the editor ---
  // Two buttons near the bottom of the panel. "Play Freeplay" is greyed out
  // and cannot be clicked while the map is not playable. Esc also goes back.
  const float bottom = sidePanel.y + sidePanel.height - 64;
  if (drawButton({left, bottom, 240, 44}, "Play Freeplay", playable)) action = Action::Play;
  if (drawButton({left + 260, bottom, 240, 44}, "Back to menu")) action = Action::Back;
  if (IsKeyPressed(KEY_ESCAPE)) action = Action::Back;

  return action;
}
