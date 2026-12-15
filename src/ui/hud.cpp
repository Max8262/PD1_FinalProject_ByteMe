// hud.cpp
// <AI assisted>
// Draws the side panel next to the board. It only reads the game (score,
// effects, rules) and writes it out as text and bars, from the top of the
// panel downwards.
#include "ui/hud.h"

#include <string>

#include "core/game_config.h"
#include "ui/board_view.h"
#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file. These are
// helpers for drawGameHud at the bottom.
namespace {

const int padding = 16;  // Space between the panel's edge and its content.
const int lineGap = 6;   // Space between one line of text and the next.

// Writes lines of text down a panel, keeping track of the next free row.
// Without it every line would need its y position worked out by hand.
class TextColumn {
 public:
  // Starts at the panel's top-left corner, moved in by the padding. The
  // width leaves the padding free on both sides. static_cast<int> turns the
  // Rectangle's float values into whole pixels.
  explicit TextColumn(Rectangle panel)
      : x_(static_cast<int>(panel.x) + padding),
        y_(static_cast<int>(panel.y) + padding),
        width_(static_cast<int>(panel.width) - 2 * padding) {}

  // Writes one line of text and moves down to the next row.
  void line(const char* text, int fontSize, Color color) {
    DrawText(text, x_, y_, fontSize, color);
    y_ += fontSize + lineGap;
  }

  // Draws a progress bar across the column (10 pixels high) and moves down.
  void bar(float fraction, Color fill) {
    const Rectangle bounds = {static_cast<float>(x_), static_cast<float>(y_),
                              static_cast<float>(width_), 10.0f};
    drawProgressBar(bounds, fraction, fill);
    y_ += 10 + lineGap;
  }

  // Leaves some empty space. `= 10` is the default when no number is given.
  void gap(int pixels = 10) { y_ += pixels; }

 private:
  int x_;      // Left edge of the column.
  int y_;      // Top of the next free row; grows as lines are added.
  int width_;  // How wide the content may be.
};

// Lists every effect that is currently running with its time left.
// `TextColumn&` (no const) is a reference to the caller's column, so the
// lines added here move the caller's position down too.
void drawActiveEffects(const Game& game, TextColumn& column) {
  column.line("Effects", theme::textSize, theme::textDimColor);
  bool any = false;

  // Go through every effect type. EffectType is an `enum class`; its values
  // are numbered 0, 1, 2, ... and Count is how many there are, so
  // static_cast converts the loop number into an effect type.
  for (int i = 0; i < static_cast<int>(EffectType::Count); i++) {
    const EffectType type = static_cast<EffectType>(i);
    if (!game.effects().active(type)) continue;  // Not running: skip it.
    any = true;

    // The name and the seconds left, in the effect's own colour, with a bar
    // underneath that empties as the effect runs out.
    // TextFormat works like printf: %s is a text, %.1f a number with one
    // decimal. Example: "Tarnished Chip  4.2s".
    const char* text = TextFormat("%s  %.1fs", effectName(type), game.effects().remaining(type));
    column.line(text, theme::textSize, effectColor(type));
    column.bar(game.effects().fraction(type), effectColor(type));
    column.gap(6);
  }
  if (!any) column.line("  none", theme::smallSize, theme::textDimColor);
}

}  // namespace

// Draws the two side panels. They only show the numbers that change while
// playing. The left panel is about money: the Debt and today's pot. The right
// panel is about the snake: what a coin pays, the coin chance, the length and
// the active effects. What the items and keys do is explained on the intro
// page (intro_page.cpp).
void drawGameHud(const Game& game, Rectangle leftPanel, Rectangle rightPanel) {
  const GameRules& rules = game.rules();

  // ----- Left panel: money -----
  drawPanel(leftPanel);
  TextColumn left(leftPanel);

  // The day (the round number) is the heading.
  left.line(TextFormat("Day %d", game.roundNumber()), theme::headingSize, theme::accentColor);
  left.gap();

  // The Debt: Snake Dollars won back so far, out of 1,000,000.
  // The text is built by joining std::strings with +.
  const std::string goalLine = "of " + formatNumber(rules.goalScore);
  left.line("Debt paid", theme::smallSize, theme::textDimColor);
  left.line(formatNumber(game.score()).c_str(), theme::headingSize, theme::textColor);
  left.line(goalLine.c_str(), theme::smallSize, theme::textDimColor);

  // The bar shows the same thing as a fraction. One number is converted
  // to float first, because dividing two ints would drop the fraction.
  left.bar(static_cast<float>(game.score()) / rules.goalScore, theme::accentColor);
  left.gap();

  // The pot: the money collected today but not banked yet.
  left.line("Today's pot", theme::smallSize, theme::textDimColor);
  left.line(formatNumber(game.roundMoney()).c_str(), theme::headingSize, theme::textColor);
  left.gap();

  // How many of the day's 20 apples have been eaten.
  const std::string appleLine = "Apple " + std::to_string(game.applesThisRound()) + " of " +
                                std::to_string(config::applesPerRound);
  left.line(appleLine.c_str(), theme::textSize, theme::textColor);
  const float roundFraction =
      static_cast<float>(game.applesThisRound()) / config::applesPerRound;
  left.bar(roundFraction, theme::goodColor);

  // ----- Right panel: the snake -----
  drawPanel(rightPanel);
  TextColumn right(rightPanel);

  // What a coin pays right now, with the slot machine boost if there is one.
  right.line("A coin pays", theme::smallSize, theme::textDimColor);
  right.line(formatNumber(game.coinValue()).c_str(), theme::headingSize, theme::textColor);
  if (game.coinBoost() > 1.0f) {
    right.line(TextFormat("x%.2f from jackpots", game.coinBoost()), theme::smallSize,
               theme::goodColor);
  }
  right.gap();

  // The Percentage: the chance, rolled once a second, that a coin appears.
  right.line("Coin chance", theme::smallSize, theme::textDimColor);
  right.line(TextFormat("%d%% a second", game.percentage()), theme::textSize, theme::textColor);
  right.gap();

  right.line("Length", theme::smallSize, theme::textDimColor);
  right.line(TextFormat("%d", game.snake().length()), theme::textSize, theme::textColor);
  right.gap();

  drawActiveEffects(game, right);
}
