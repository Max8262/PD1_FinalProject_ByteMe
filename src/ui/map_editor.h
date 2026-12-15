// map_editor.h
// <AI assisted>
// The Custom Map Maker (PRD 1.1): free draw, preset shapes, or an N x M grid.
// The player draws the map that Freeplay is played on. App (src/app) shows
// this screen and takes the finished map from map().
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include "core/game_map.h"
#include "ui/widgets.h"

class MapEditor {
 public:
  // What the user asked for this frame: nothing (stay in the editor), play
  // the map, or go back to the menu. An `enum class` is a type whose only
  // possible values are the names listed, written as Action::Play and so on.
  enum class Action { None, Play, Back };

  // Starts the editor with a copy of `initialMap` to draw on. `explicit`
  // stops the compiler from silently turning a GameMap into a MapEditor.
  explicit MapEditor(const GameMap& initialMap);

  // Handles the mouse/keyboard and draws the screen. Call once per frame.
  Action updateAndDraw();

  // The map as it is drawn right now. Returned by `const` reference, so the
  // caller can read it without a copy being made.
  const GameMap& map() const { return map_; }

  // A map can be played when its floor is big enough and in one piece.
  // `static` means it is called without an editor: MapEditor::isPlayable(map).
  static bool isPlayable(const GameMap& map);

 private:
  void paintWithMouse();
  void drawCanvas() const;
  int clampedFieldSize(const NumberField& field) const;

  GameMap map_;              // The map being drawn.
  NumberField widthField_;   // The "Width (N)" input box.
  NumberField heightField_;  // The "Height (M)" input box.
  int presetIndex_ = 0;      // The preset shape shown last; the button shows the one after it.
  bool readyToPaint_ = false;  // False until the mouse is released after the editor opens.
};
