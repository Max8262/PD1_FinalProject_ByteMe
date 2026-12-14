// widgets.h
// Small immediate-mode UI pieces: call them every frame between
// BeginDrawing() and EndDrawing(); they draw themselves and report clicks.
#pragma once

#include <string>

#include "raylib.h"

// Draws a button. Returns true on the frame it is clicked.
bool drawButton(Rectangle bounds, const char* label, bool enabled = true);

// Draws text horizontally centred on `centerX`.
void drawTextCentered(const char* text, int centerX, int y, int fontSize, Color color);

// Draws text broken into lines no wider than `maxWidth` pixels. Returns the
// y position just below the last line.
int drawTextWrapped(const std::string& text, int x, int y, int maxWidth, int fontSize,
                    Color color);

// Draws a filled panel with a border.
void drawPanel(Rectangle bounds);

// A horizontal bar filled from the left. `fraction` is 0..1.
void drawProgressBar(Rectangle bounds, float fraction, Color fill);

// A box the user can click and type a whole number into.
class NumberField {
 public:
  explicit NumberField(int initialValue);

  // Handles focus + typing and draws the box.
  void updateAndDraw(Rectangle bounds);

  int value() const;  // 0 while the box is empty.
  void setValue(int value);

 private:
  static constexpr int kMaxDigits = 2;

  std::string text_;
  bool focused_ = false;
};
