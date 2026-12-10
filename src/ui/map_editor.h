// map_editor.h
// The Custom Map Maker (PRD 1.1): free draw, preset shapes, or an N x M grid.
#pragma once

#include "core/game_map.h"
#include "ui/widgets.h"

class MapEditor {
 public:
  // What the user asked for this frame.
  enum class Action { None, Play, Back };

  explicit MapEditor(const GameMap& initialMap);

  // Handles the mouse/keyboard and draws the screen. Call once per frame.
  Action updateAndDraw();

  const GameMap& map() const { return map_; }

  // A map can be played when its floor is big enough and in one piece.
  static bool isPlayable(const GameMap& map);

 private:
  void paintWithMouse();
  void drawCanvas() const;
  int clampedFieldSize(const NumberField& field) const;

  GameMap map_;
  NumberField widthField_;
  NumberField heightField_;
  int presetIndex_ = 0;  // The next preset "Random shape" will show.
};
