// casino_view.cpp
// <AI assisted>
// The drawing functions declared in casino_view.h: the roulette wheel with
// its 37 coloured pockets and ball, one reel of the slot machine, and the
// big clickable cards used on both gambling screens.
#include "ui/casino_view.h"

#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file.
namespace {

// The wheel has 37 pockets, so each one is this many degrees wide.
const float pocketDegrees = 360.0f / wheelPockets;

// What is printed on each of the four slot machine symbols, and its colour.
const char* const symbolText[slotSymbols] = {"7", "$", "A", "K"};
const Color symbolColor[slotSymbols] = {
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
  return -(pocket + 0.5f) * pocketDegrees;
}

void drawRouletteWheel(Vector2 center, float radius, float rotationDegrees) {
  // The pockets: one wedge (a slice of the circle) each.
  for (int pocket = 0; pocket < wheelPockets; pocket++) {
    // raylib measures angles clockwise from the right-hand side, so the top
    // of the circle is at -90 degrees.
    const float start = rotationDegrees + pocket * pocketDegrees - 90.0f;
    const float end = start + pocketDegrees;
    const Color color = pocketPaint(pocketColor(pocket));
    DrawCircleSector(center, radius, start, end, 4, color);
  }
  // A ring round the outside, so the black pockets stand out from the
  // background.
  DrawRing(center, radius, radius + 4.0f, 0.0f, 360.0f, 64, theme::panelBorderColor);

  // The hub covers the middle of the wedges, leaving a ring of pockets.
  const float hubRadius = radius * 0.64f;
  DrawCircleV(center, hubRadius, theme::backgroundColor);
  DrawRing(center, hubRadius, hubRadius + 3.0f, 0.0f, 360.0f, 64, theme::panelBorderColor);

  // The ball stays at the top; the wheel turns underneath it.
  const Vector2 ball = {center.x, center.y - radius + 16.0f};
  DrawCircleV(ball, 11.0f, theme::backgroundColor);
  DrawCircleV(ball, 9.0f, WHITE);
}

void drawSlotReel(Rectangle box, int symbol, bool stopped, bool highlighted) {
  // The box, with a green border when it is part of a winning result.
  Color border = theme::panelBorderColor;
  if (highlighted) border = theme::goodColor;
  DrawRectangleRec(box, theme::panelColor);
  DrawRectangleLinesEx(box, 3.0f, border);

  // The symbol: in its own colour once the reel has stopped, grey while it
  // is still spinning.
  Color color = theme::textDimColor;
  if (stopped) color = symbolColor[symbol];

  const int fontSize = 120;
  const int centerX = static_cast<int>(box.x + box.width / 2);
  const int textY = static_cast<int>(box.y + (box.height - fontSize) / 2);
  drawTextCentered(symbolText[symbol], centerX, textY, fontSize, color);
}

bool drawChoiceCard(Rectangle box, const char* topText, const char* mainText, int mainSize,
                    Color fill) {
  // The card lights up with a gold border while the mouse is over it.
  const bool hovered = CheckCollisionPointRec(GetMousePosition(), box);
  Color border = theme::panelBorderColor;
  if (hovered) border = theme::accentColor;
  DrawRectangleRec(box, fill);
  DrawRectangleLinesEx(box, 3.0f, border);

  // Two lines of text, centred as a pair: a small one above a larger one.
  const int topSize = 26;
  const int gap = 10;
  const int textHeight = topSize + gap + mainSize;
  const int centerX = static_cast<int>(box.x + box.width / 2);
  const int topY = static_cast<int>(box.y + (box.height - textHeight) / 2);
  drawTextCentered(topText, centerX, topY, topSize, theme::textColor);
  drawTextCentered(mainText, centerX, topY + topSize + gap, mainSize, theme::textColor);

  // Clicked = the mouse is over the card and the left button went down
  // this frame.
  return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}
