#include "ui/map_editor.h"

#include <algorithm>

#include "raylib.h"
#include "ui/board_view.h"
#include "ui/theme.h"

namespace {

const Rectangle kCanvasArea = {20, 20, 680, 680};
const Rectangle kSidePanel = {720, 20, 540, 680};
const int kMinPlayableCells = 20;

}  // namespace

MapEditor::MapEditor(const GameMap& initialMap)
    : map_(initialMap), widthField_(initialMap.width()), heightField_(initialMap.height()) {}

bool MapEditor::isPlayable(const GameMap& map) {
  return map.count(Cell::Floor) >= kMinPlayableCells && map.isFloorConnected();
}

// Reads a size box, keeping the value inside the allowed map sizes.
int MapEditor::clampedFieldSize(const NumberField& field) const {
  return std::clamp(field.value(), GameMap::kMinSize, GameMap::kMaxSize);
}

// Free draw: left mouse button paints floor, right button erases.
void MapEditor::paintWithMouse() {
  const bool painting = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  const bool erasing = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
  if (!painting && !erasing) return;

  const BoardLayout layout = computeBoardLayout(map_, kCanvasArea);
  Vec2i cell;
  if (cellAtPoint(layout, map_, GetMousePosition(), cell)) {
    map_.set(cell, painting ? Cell::Floor : Cell::Void);
  }
}

void MapEditor::drawCanvas() const {
  const BoardLayout layout = computeBoardLayout(map_, kCanvasArea);

  // Show every cell of the canvas, so the user can see where they can draw.
  for (int y = 0; y < map_.height(); y++) {
    for (int x = 0; x < map_.width(); x++) {
      const Rectangle cell = cellRectangle(layout, {x, y});
      DrawRectangleRec(cell, theme::kEditorEmptyCell);
      DrawRectangleLinesEx(cell, 1.0f, theme::kBackground);
    }
  }
  drawMapCells(map_, layout);
}

MapEditor::Action MapEditor::updateAndDraw() {
  Action action = Action::None;

  paintWithMouse();
  drawCanvas();
  drawPanel(kSidePanel);

  const float left = kSidePanel.x + 20;
  float y = kSidePanel.y + 20;

  DrawText("Map Maker", static_cast<int>(left), static_cast<int>(y), theme::kHeadingSize,
           theme::kAccent);
  y += 44;
  DrawText("Left mouse: draw floor      Right mouse: erase", static_cast<int>(left),
           static_cast<int>(y), theme::kSmallSize, theme::kTextDim);
  y += 40;

  // --- N x M grid ---
  DrawText("Width (N)", static_cast<int>(left), static_cast<int>(y) + 10, theme::kTextSize,
           theme::kText);
  widthField_.updateAndDraw({left + 130, y, 70, 40});
  DrawText("Height (M)", static_cast<int>(left) + 230, static_cast<int>(y) + 10,
           theme::kTextSize, theme::kText);
  heightField_.updateAndDraw({left + 370, y, 70, 40});
  y += 46;
  DrawText(TextFormat("Sizes from %d to %d", GameMap::kMinSize, GameMap::kMaxSize),
           static_cast<int>(left), static_cast<int>(y), theme::kSmallSize, theme::kTextDim);
  y += 30;

  if (drawButton({left, y, 240, 44}, "Make N x M grid")) {
    const int width = clampedFieldSize(widthField_);
    const int height = clampedFieldSize(heightField_);
    map_ = GameMap::fromShape(MapShape::Rectangle, width, height);
    widthField_.setValue(width);
    heightField_.setValue(height);
  }

  // --- Preset shapes: each press shows the next one ---
  if (drawButton({left + 260, y, 240, 44}, "Random shape")) {
    const int presetCount = static_cast<int>(MapShape::Count);
    presetIndex_ = (presetIndex_ + 1) % presetCount;
    map_ = GameMap::fromShape(static_cast<MapShape>(presetIndex_), map_.width(), map_.height());
  }
  y += 60;

  if (drawButton({left, y, 240, 44}, "Clear canvas")) {
    map_ = GameMap(map_.width(), map_.height(), Cell::Void);
  }
  y += 80;

  // --- Status ---
  const bool playable = isPlayable(map_);
  DrawText(TextFormat("Canvas: %d x %d     Floor cells: %d", map_.width(), map_.height(),
                      map_.count(Cell::Floor)),
           static_cast<int>(left), static_cast<int>(y), theme::kTextSize, theme::kText);
  y += 30;
  DrawText(playable ? "This map is ready to play."
                    : "Draw at least 20 floor cells, all connected.",
           static_cast<int>(left), static_cast<int>(y), theme::kTextSize,
           playable ? theme::kGood : theme::kBad);

  // --- Leave the editor ---
  const float bottom = kSidePanel.y + kSidePanel.height - 64;
  if (drawButton({left, bottom, 240, 44}, "Play Freeplay", playable)) action = Action::Play;
  if (drawButton({left + 260, bottom, 240, 44}, "Back to menu")) action = Action::Back;
  if (IsKeyPressed(KEY_ESCAPE)) action = Action::Back;

  return action;
}
