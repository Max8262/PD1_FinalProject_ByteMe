// casino_view.cpp
// Drawing for the roulette wheel and the slot machine (see casino_view.h).
#include "ui/casino_view.h"

#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file.
namespace {

// The wheel has 37 pockets, so each one is this many degrees wide.
const float kPocketDegrees = 360.0f / kWheelPockets;

// What is printed on each of the four slot machine symbols, and its colour.
const char* const kSymbolText[kSlotSymbols] = {"7", "$", "A", "K"};
const Color kSymbolColor[kSlotSymbols] = {
    {240, 90, 90, 255}, {255, 200, 60, 255}, {90, 220, 255, 255}, {230, 232, 240, 255}};

}  // namespace

Color pocketPaint(PocketColor color) {
  switch (color) {
    case PocketColor::Green: return {42, 157, 92, 255};
    case PocketColor::Red:   return {200, 65, 60, 255};
    case PocketColor::Black: return {28, 32, 44, 255};
  }
  return WHITE;  // Never reached: the switch covers every colour.
}

float wheelRotationFor(int pocket) {
  // Pocket 0 starts at the top and the pockets go round clockwise. Turning
  // the wheel back by "pocket and a half" pockets puts the middle of that
  // pocket at the top.
  return -(pocket + 0.5f) * kPocketDegrees;
}

void drawRouletteWheel(Vector2 center, float radius, float rotationDegrees, int shownNumber) {
  // The pockets: one wedge (a slice of the circle) each.
  for (int pocket = 0; pocket < kWheelPockets; pocket++) {
    // raylib measures angles clockwise from the right-hand side, so the top
    // of the circle is at -90 degrees.
    const float start = rotationDegrees + pocket * kPocketDegrees - 90.0f;
    const float end = start + kPocketDegrees;
    const Color color = pocketPaint(pocketColor(wheelNumber(pocket)));
    DrawCircleSector(center, radius, start, end, 4, color);
  }
  // A ring round the outside, so the black pockets stand out from the
  // background.
  DrawRing(center, radius, radius + 4.0f, 0.0f, 360.0f, 64, theme::kPanelBorder);

  // The hub covers the middle of the wedges and shows the winning number.
  const float hubRadius = radius * 0.64f;
  DrawCircleV(center, hubRadius, theme::kBackground);
  DrawRing(center, hubRadius, hubRadius + 3.0f, 0.0f, 360.0f, 64, theme::kPanelBorder);
  if (shownNumber >= 0) {
    // The number takes the colour of its pocket (white for black pockets,
    // which would not show on the dark hub).
    const PocketColor color = pocketColor(shownNumber);
    Color textColor = pocketPaint(color);
    if (color == PocketColor::Black) textColor = theme::kText;

    const int fontSize = 84;
    drawTextCentered(TextFormat("%d", shownNumber), static_cast<int>(center.x),
                     static_cast<int>(center.y) - fontSize / 2, fontSize, textColor);
  }

  // The ball stays at the top; the wheel turns underneath it.
  const Vector2 ball = {center.x, center.y - radius + 16.0f};
  DrawCircleV(ball, 11.0f, theme::kBackground);
  DrawCircleV(ball, 9.0f, WHITE);
}

void drawSlotReel(Rectangle box, int symbol, bool stopped, bool highlighted) {
  // The box, with a green border when it is part of a winning result.
  Color border = theme::kPanelBorder;
  if (highlighted) border = theme::kGood;
  DrawRectangleRec(box, theme::kPanel);
  DrawRectangleLinesEx(box, 3.0f, border);

  // The symbol: in its own colour once the reel has stopped, grey while it
  // is still spinning.
  Color color = theme::kTextDim;
  if (stopped) color = kSymbolColor[symbol];

  const int fontSize = 120;
  const int centerX = static_cast<int>(box.x + box.width / 2);
  const int textY = static_cast<int>(box.y + (box.height - fontSize) / 2);
  drawTextCentered(kSymbolText[symbol], centerX, textY, fontSize, color);
}

bool drawChoiceCard(Rectangle box, const char* topText, const char* mainText, int mainSize,
                    Color fill) {
  // The card lights up with a gold border while the mouse is over it.
  const bool hovered = CheckCollisionPointRec(GetMousePosition(), box);
  Color border = theme::kPanelBorder;
  if (hovered) border = theme::kAccent;
  DrawRectangleRec(box, fill);
  DrawRectangleLinesEx(box, 3.0f, border);

  // Two lines of text, centred as a pair: a small one above a larger one.
  const int topSize = 26;
  const int gap = 10;
  const int textHeight = topSize + gap + mainSize;
  const int centerX = static_cast<int>(box.x + box.width / 2);
  const int topY = static_cast<int>(box.y + (box.height - textHeight) / 2);
  drawTextCentered(topText, centerX, topY, topSize, theme::kText);
  drawTextCentered(mainText, centerX, topY + topSize + gap, mainSize, theme::kText);

  // Clicked = the mouse is over the card and the left button went down
  // this frame.
  return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
