// intro_page.cpp
// <AI assisted>
// The "How to play" page declared in intro_page.h. The top of the file holds
// the page's text as three lists (the goal, the items, the controls); the
// rest draws those lists in three panels and reports Start or Back.
#include "ui/intro_page.h"

#include "core/item.h"
#include "raylib.h"
#include "ui/board_view.h"
#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file.
namespace {

// ===========================================================================
// EDIT HERE: the text of the page
// ===========================================================================
// Add, remove or reword entries freely. Each list is drawn top to bottom in
// its own panel. The Items panel has room for about 12 rows, the Controls
// panel for 4 (its rows are taller) and the Odds panel for 5.

// Panel 1, "The goal": one entry is one paragraph. Long paragraphs wrap.
const char* const goalParagraphs[] = {
    "You're a snake that likes to go all in.",
    "You screwed up, and now you owe the casino 1,000,000 Snake Dollars.",
    "The only way to pay it back is to bet your way there.",
    "Snake Dollars fill this round's pot. A crash restarts the day: the pot, your length and the apples reset.",
    "The 20th apple ends the round. At the roulette wheel, keep the pot or bet it.",
    "Money you bank is safe for good.",
};

// Panel 2, "Items": the item (for its icon and name) and what it does.
struct ItemLine {
  ItemType type;
  const char* text;
};
const ItemLine itemLines[] = {
    {ItemType::Coin, "money for this round's pot"},
    {ItemType::Apple, "grow and speed up; 20 end the day"},
    {ItemType::JackpotApple, "spin the slot machine"},
    {ItemType::SpeedUp, "faster for a while"},
    {ItemType::SpeedDown, "slower for a while"},
    {ItemType::ReverseControl, "controls flipped"},
    {ItemType::HeadInversion, "head and tail swap"},
    {ItemType::Protection, "one crash costs nothing"},
    {ItemType::Portal, "teleports you"},
    {ItemType::Magnet, "pulls Snake Dollars in"},
};

// Panel 3, "Controls": the key(s) and what they do.
struct ControlLine {
  const char* keys;
  const char* action;
};
const ControlLine controlLines[] = {
    {"W A S D / arrows", "move"},
    {"Space / Enter", "skip an animation"},
    {"Esc", "back to the menu"},
    {"F11", "full screen"},
};

// Panel 4, "Odds": one entry is one line. The numbers must match the game:
// the roulette wheel has 37 pockets (18 red, 18 black, 1 green), and the slot
// machine has 3 reels of 4 symbols, which makes 64 possible results (24 with
// no match, 36 with a pair, 4 with three alike).
const char* const oddsLines[] = {
    "Red or Black: 49% chance, pays x2",
    "Green: 3% chance, pays x45",
    "Slot, no match (38%): x1.3 or +3%",
    "Slot, a pair (56%): x1.6 or +6%",
    "Slot, three alike (6%): x2 or +9%",
};

// ===========================================================================
// Layout (pixels, on the 1280 x 720 screen)
// ===========================================================================
// A raylib Rectangle is {x, y, width, height}.
const Rectangle goalPanel = {40, 130, 370, 460};
const Rectangle itemsPanel = {430, 130, 420, 460};
const Rectangle controlsPanel = {870, 130, 370, 262};
const Rectangle oddsPanel = {870, 404, 370, 186};
const Rectangle backButton = {40, 620, 240, 52};
const Rectangle startButton = {1000, 620, 240, 52};

const int padding = 18;    // Space between a panel's edge and its content.
const int rowHeight = 34;  // Height of one row in the Items and Controls panels.

// Draws a panel with its heading and returns the y position where the
// panel's content should start.
int drawPanelWithHeading(Rectangle panel, const char* heading) {
  drawPanel(panel);
  const int x = static_cast<int>(panel.x) + padding;
  const int y = static_cast<int>(panel.y) + padding;
  DrawText(heading, x, y, theme::headingSize, theme::accentColor);
  return y + theme::headingSize + 16;
}

}  // namespace

IntroAction updateAndDrawIntroPage() {
  drawTextCentered("HOW TO PLAY", 640, 44, 48, theme::accentColor);

  // --- Panel 1: the goal, as wrapped paragraphs ---
  int y = drawPanelWithHeading(goalPanel, "The goal");
  const int goalX = static_cast<int>(goalPanel.x) + padding;
  const int goalWidth = static_cast<int>(goalPanel.width) - 2 * padding;
  // A range-based for: `paragraph` is each entry of the list in turn.
  for (const char* paragraph : goalParagraphs) {
    // drawTextWrapped returns where the text ended; add a gap after it.
    y = drawTextWrapped(paragraph, goalX, y, goalWidth, theme::smallSize, theme::textColor) + 12;
  }

  // --- Panel 2: the items, one row each: icon, name, what it does ---
  y = drawPanelWithHeading(itemsPanel, "Items");
  const int itemsX = static_cast<int>(itemsPanel.x) + padding;
  for (const ItemLine& line : itemLines) {
    const Rectangle icon = {static_cast<float>(itemsX), static_cast<float>(y), 24.0f, 24.0f};
    drawItemIcon(line.type, icon);
    // TextFormat works like printf: each %s is replaced by the next text.
    DrawText(TextFormat("%s: %s", itemName(line.type), line.text), itemsX + 36, y + 4,
             theme::smallSize, theme::textColor);
    y += rowHeight;
  }

  // --- Panel 3: the controls, one row each: the keys, with the action under them ---
  y = drawPanelWithHeading(controlsPanel, "Controls");
  const int controlsX = static_cast<int>(controlsPanel.x) + padding;
  for (const ControlLine& line : controlLines) {
    DrawText(line.keys, controlsX, y, theme::smallSize, theme::accentColor);
    DrawText(line.action, controlsX, y + 20, theme::smallSize, theme::textColor);
    y += rowHeight + 14;
  }

  // --- Panel 4: the odds of the roulette wheel and the slot machine ---
  y = drawPanelWithHeading(oddsPanel, "Odds");
  const int oddsX = static_cast<int>(oddsPanel.x) + padding;
  for (const char* line : oddsLines) {
    DrawText(line, oddsX, y, theme::smallSize, theme::textColor);
    y += 22;
  }

  // --- Leaving the page: buttons, or Enter / Esc ---
  IntroAction action = IntroAction::None;
  if (drawButton(backButton, "Back  (Esc)")) action = IntroAction::Back;
  if (drawButton(startButton, "Start  (Enter)")) action = IntroAction::Start;
  if (IsKeyPressed(KEY_ESCAPE)) action = IntroAction::Back;
  if (IsKeyPressed(KEY_ENTER)) action = IntroAction::Start;
  return action;
}
