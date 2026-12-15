// widgets.cpp
// <AI assisted>
// The code for the shared UI pieces declared in widgets.h: buttons, text
// helpers, panels, the progress bar and the number input box.
#include "ui/widgets.h"

#include <algorithm>
#include <cstdlib>

#include "ui/theme.h"

// Draws a button and tells the caller if it was clicked this frame. Drawing
// and click checking happen in the same call ("immediate mode"), so screens
// just write `if (drawButton(...)) { do something }` every frame.
bool drawButton(Rectangle bounds, const char* label, bool enabled) {
  // The mouse is "hovering" when its position is inside the button's
  // rectangle. A disabled button never counts as hovered.
  const bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);

  // Pick the colours: greyed out when disabled, lighter when hovered.
  Color fill = theme::buttonColor;
  Color textColor = theme::textColor;
  if (!enabled) {
    fill = theme::buttonDisabledColor;
    textColor = theme::textDimColor;
  } else if (hovered) {
    fill = theme::buttonHoverColor;
  }

  // The button itself: a filled rectangle with a 2 pixel border.
  DrawRectangleRec(bounds, fill);
  DrawRectangleLinesEx(bounds, 2.0f, theme::panelBorderColor);

  // The label goes in the middle. Rectangles use float but text positions
  // are whole pixels, so static_cast<int> converts (it drops the fraction).
  const int centerX = static_cast<int>(bounds.x + bounds.width / 2);
  const int textY = static_cast<int>(bounds.y + (bounds.height - theme::textSize) / 2);
  drawTextCentered(label, centerX, textY, theme::textSize, textColor);

  // IsMouseButtonPressed is true only on the frame the mouse button goes
  // down, so holding the button does not click again and again.
  return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Draws text so that its middle is at `centerX`. DrawText wants the left
// edge, so half of the text's width is subtracted. MeasureText gives the
// width in pixels a text would have at that font size.
void drawTextCentered(const char* text, int centerX, int y, int fontSize, Color color) {
  const int textWidth = MeasureText(text, fontSize);
  DrawText(text, centerX - textWidth / 2, y, fontSize, color);
}

// Draws a long text over several lines (word wrap), because DrawText itself
// never starts a new line. Returns the y position just below the last line.
int drawTextWrapped(const std::string& text, int x, int y, int maxWidth, int fontSize,
                    Color color) {
  const int lineHeight = fontSize + 6;  // The text height plus a small gap.
  std::string line;                     // The line being built.
  size_t wordStart = 0;                 // Where the next word starts in `text`.

  // Add one word at a time; when the line gets too wide, draw it and start
  // a new one with that word.
  while (wordStart < text.size()) {
    // A word ends at the next space. find returns npos when there are no
    // more spaces, which means the last word runs to the end of the text.
    size_t wordEnd = text.find(' ', wordStart);
    if (wordEnd == std::string::npos) wordEnd = text.size();
    const std::string word = text.substr(wordStart, wordEnd - wordStart);

    // What the line would be with this word added.
    std::string longer = word;
    if (!line.empty()) longer = line + " " + word;

    // c_str() gives the C-style text that raylib's functions expect.
    if (!line.empty() && MeasureText(longer.c_str(), fontSize) > maxWidth) {
      DrawText(line.c_str(), x, y, fontSize, color);
      y += lineHeight;
      line = word;
    } else {
      line = longer;
    }
    wordStart = wordEnd + 1;  // Skip the space.
  }

  // Draw what is left in the last line.
  if (!line.empty()) {
    DrawText(line.c_str(), x, y, fontSize, color);
    y += lineHeight;
  }
  return y;
}

// Draws the background box used behind menus and the side panel.
void drawPanel(Rectangle bounds) {
  DrawRectangleRec(bounds, theme::panelColor);
  DrawRectangleLinesEx(bounds, 2.0f, theme::panelBorderColor);
}

// Draws a bar that is partly filled, for example the Debt bar.
void drawProgressBar(Rectangle bounds, float fraction, Color fill) {
  // Keep the fraction between 0 and 1 so the fill never leaves the bar.
  fraction = std::clamp(fraction, 0.0f, 1.0f);

  // Empty bar first, then the filled part on top, then the border.
  const Rectangle filled = {bounds.x, bounds.y, bounds.width * fraction, bounds.height};
  DrawRectangleRec(bounds, theme::backgroundColor);
  DrawRectangleRec(filled, fill);
  DrawRectangleLinesEx(bounds, 1.0f, theme::panelBorderColor);
}

// Creates the box already showing `initialValue`.
NumberField::NumberField(int initialValue) {
  setValue(initialValue);
}

// Returns the typed number. The box stores text, so atoi converts the
// digits to an int. An empty box counts as 0.
int NumberField::value() const {
  if (text_.empty()) return 0;
  return std::atoi(text_.c_str());
}

// Replaces what the box shows; to_string turns the number into text.
void NumberField::setValue(int value) {
  text_ = std::to_string(value);
}

// Handles clicks and typing for the box, then draws it. Call once per frame.
void NumberField::updateAndDraw(Rectangle bounds) {
  // Clicking the box focuses it; clicking anywhere else lets go.
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    focused_ = CheckCollisionPointRec(GetMousePosition(), bounds);
  }

  if (focused_) {
    // Several characters can be typed in one frame, so keep asking raylib for
    // the next one. GetCharPressed() returns 0 once they have run out.
    for (int key = GetCharPressed(); key > 0; key = GetCharPressed()) {
      // Only digits are accepted, and only while there is room.
      const bool isDigit = key >= '0' && key <= '9';
      if (isDigit && static_cast<int>(text_.size()) < maxDigits) {
        text_.push_back(static_cast<char>(key));
      }
    }
    // Backspace removes the last digit.
    if (IsKeyPressed(KEY_BACKSPACE) && !text_.empty()) text_.pop_back();
  }

  // The box: a gold border shows that it is focused.
  Color border = theme::panelBorderColor;
  if (focused_) border = theme::accentColor;
  DrawRectangleRec(bounds, theme::backgroundColor);
  DrawRectangleLinesEx(bounds, 2.0f, border);

  // A trailing underscore shows where typing goes.
  std::string shown = text_;
  if (focused_) shown = text_ + "_";
  const int textY = static_cast<int>(bounds.y + (bounds.height - theme::textSize) / 2);
  DrawText(shown.c_str(), static_cast<int>(bounds.x) + 10, textY, theme::textSize, theme::textColor);
}

// Writes a number with commas between the thousands: 1234567 -> "1,234,567".
std::string formatNumber(int value) {
  std::string digits = std::to_string(value);

  // Start 3 digits from the end and walk left 3 at a time, putting a comma
  // in at each stop. The loop ends before position 0, so no comma is put in
  // front of the number.
  for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3) digits.insert(i, ",");
  return digits;
}
