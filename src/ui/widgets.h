// widgets.h
// <AI assisted>
// Small UI pieces shared by every screen: buttons, text helpers, panels, a
// progress bar and a number input box.
//
// They are "immediate mode": nothing is created once and kept. Instead they
// are called every frame between BeginDrawing() and EndDrawing(); each call
// draws the piece and, for a button, also reports whether it was clicked.
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include <string>

#include "raylib.h"

// Draws a button. Returns true on the frame it is clicked. A button with
// `enabled` false is greyed out and cannot be clicked. `= true` is a default
// value: callers that leave the argument out get an enabled button.
bool drawButton(Rectangle bounds, const char* label, bool enabled = true);

// Draws text horizontally centred on `centerX`. `y` is the top of the text.
void drawTextCentered(const char* text, int centerX, int y, int fontSize, Color color);

// Draws text broken into lines no wider than `maxWidth` pixels. Returns the
// y position just below the last line.
// `const std::string&` passes the text by reference: the function reads the
// caller's string without copying it, and `const` promises not to change it.
int drawTextWrapped(const std::string& text, int x, int y, int maxWidth, int fontSize,
                    Color color);

// Writes a number with commas between the thousands: 1234567 -> "1,234,567".
std::string formatNumber(int value);

// Draws a filled panel with a border.
void drawPanel(Rectangle bounds);

// A horizontal bar filled from the left. `fraction` is 0..1.
void drawProgressBar(Rectangle bounds, float fraction, Color fill);

// A box the user can click and type a whole number into. Unlike the functions
// above it is a class, because it has to remember what was typed and whether
// it is selected from one frame to the next.
class NumberField {
 public:
  // `explicit` stops the compiler from silently turning an int into a
  // NumberField; it must be written out.
  explicit NumberField(int initialValue);

  // Handles clicks and typing, and draws the box. Call once per frame.
  void updateAndDraw(Rectangle bounds);

  int value() const;  // The number in the box. 0 while the box is empty.
  void setValue(int value);

 private:
  static constexpr int maxDigits = 2;  // The box accepts at most 2 digits (up to 99).

  std::string text_;      // The digits typed so far.
  bool focused_ = false;  // True after the box was clicked: typing goes into it.
};
