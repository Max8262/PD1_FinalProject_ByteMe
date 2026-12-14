#include "ui/widgets.h"

#include <algorithm>
#include <cstdlib>

#include "ui/theme.h"

bool drawButton(Rectangle bounds, const char* label, bool enabled) {
  const bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);

  Color fill = theme::kButtonDisabled;
  if (enabled) fill = hovered ? theme::kButtonHover : theme::kButton;
  DrawRectangleRec(bounds, fill);
  DrawRectangleLinesEx(bounds, 2.0f, theme::kPanelBorder);

  const int centerX = static_cast<int>(bounds.x + bounds.width / 2);
  const int textY = static_cast<int>(bounds.y + (bounds.height - theme::kTextSize) / 2);
  drawTextCentered(label, centerX, textY, theme::kTextSize,
                   enabled ? theme::kText : theme::kTextDim);

  return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void drawTextCentered(const char* text, int centerX, int y, int fontSize, Color color) {
  DrawText(text, centerX - MeasureText(text, fontSize) / 2, y, fontSize, color);
}

int drawTextWrapped(const std::string& text, int x, int y, int maxWidth, int fontSize,
                    Color color) {
  const int lineHeight = fontSize + 6;
  std::string line;
  size_t wordStart = 0;

  // Add one word at a time; when the line gets too wide, draw it and start
  // a new one with that word.
  while (wordStart < text.size()) {
    size_t wordEnd = text.find(' ', wordStart);
    if (wordEnd == std::string::npos) wordEnd = text.size();
    const std::string word = text.substr(wordStart, wordEnd - wordStart);
    const std::string longer = line.empty() ? word : line + " " + word;

    if (!line.empty() && MeasureText(longer.c_str(), fontSize) > maxWidth) {
      DrawText(line.c_str(), x, y, fontSize, color);
      y += lineHeight;
      line = word;
    } else {
      line = longer;
    }
    wordStart = wordEnd + 1;
  }
  if (!line.empty()) {
    DrawText(line.c_str(), x, y, fontSize, color);
    y += lineHeight;
  }
  return y;
}

void drawPanel(Rectangle bounds) {
  DrawRectangleRec(bounds, theme::kPanel);
  DrawRectangleLinesEx(bounds, 2.0f, theme::kPanelBorder);
}

void drawProgressBar(Rectangle bounds, float fraction, Color fill) {
  fraction = std::clamp(fraction, 0.0f, 1.0f);
  DrawRectangleRec(bounds, theme::kBackground);
  DrawRectangleRec({bounds.x, bounds.y, bounds.width * fraction, bounds.height}, fill);
  DrawRectangleLinesEx(bounds, 1.0f, theme::kPanelBorder);
}

NumberField::NumberField(int initialValue) {
  setValue(initialValue);
}

int NumberField::value() const {
  return text_.empty() ? 0 : std::atoi(text_.c_str());
}

void NumberField::setValue(int value) {
  text_ = std::to_string(value);
}

void NumberField::updateAndDraw(Rectangle bounds) {
  // Clicking the box focuses it; clicking anywhere else lets go.
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    focused_ = CheckCollisionPointRec(GetMousePosition(), bounds);
  }

  if (focused_) {
    // GetCharPressed() returns 0 once this frame's typed characters run out.
    for (int key = GetCharPressed(); key > 0; key = GetCharPressed()) {
      const bool isDigit = key >= '0' && key <= '9';
      if (isDigit && static_cast<int>(text_.size()) < kMaxDigits) {
        text_.push_back(static_cast<char>(key));
      }
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !text_.empty()) text_.pop_back();
  }

  DrawRectangleRec(bounds, theme::kBackground);
  DrawRectangleLinesEx(bounds, 2.0f, focused_ ? theme::kAccent : theme::kPanelBorder);

  // A trailing underscore shows where typing goes.
  const std::string shown = focused_ ? text_ + "_" : text_;
  const int textY = static_cast<int>(bounds.y + (bounds.height - theme::kTextSize) / 2);
  DrawText(shown.c_str(), static_cast<int>(bounds.x) + 10, textY, theme::kTextSize, theme::kText);
}
