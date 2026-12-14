// hud.cpp
// Draws the side panel next to the board. It only reads the game (score,
// effects, rules) and writes it out as text, bars and icons, from the top of
// the panel downwards.
#include "ui/hud.h"

#include <string>

#include "core/game_config.h"
#include "ui/board_view.h"
#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file. These are
// helpers for drawGameHud at the bottom.
namespace {

const int kPadding = 16;  // Space between the panel's edge and its content.
const int kLineGap = 6;   // Space between one line of text and the next.

// Writes lines of text down a panel, keeping track of the next free row.
// Without it every line would need its y position worked out by hand.
class TextColumn {
 public:
  // Starts at the panel's top-left corner, moved in by the padding. The
  // width leaves the padding free on both sides. static_cast<int> turns the
  // Rectangle's float values into whole pixels.
  explicit TextColumn(Rectangle panel)
      : x_(static_cast<int>(panel.x) + kPadding),
        y_(static_cast<int>(panel.y) + kPadding),
        width_(static_cast<int>(panel.width) - 2 * kPadding) {}

  // Writes one line of text and moves down to the next row.
  void line(const char* text, int fontSize, Color color) {
    DrawText(text, x_, y_, fontSize, color);
    y_ += fontSize + kLineGap;
  }

  // Draws a progress bar across the column (10 pixels high) and moves down.
  void bar(float fraction, Color fill) {
    const Rectangle bounds = {static_cast<float>(x_), static_cast<float>(y_),
                              static_cast<float>(width_), 10.0f};
    drawProgressBar(bounds, fraction, fill);
    y_ += 10 + kLineGap;
  }

  // Leaves some empty space. `= 10` is the default when no number is given.
  void gap(int pixels = 10) { y_ += pixels; }

  // Where the column is now, for things that are drawn by hand.
  int x() const { return x_; }
  int y() const { return y_; }
  int width() const { return width_; }

 private:
  int x_;      // Left edge of the column.
  int y_;      // Top of the next free row; grows as lines are added.
  int width_;  // How wide the content may be.
};

// Lists every effect that is currently running with its time left.
// `TextColumn&` (no const) is a reference to the caller's column, so the
// lines added here move the caller's position down too.
void drawActiveEffects(const Game& game, TextColumn& column) {
  column.line("Effects", theme::kTextSize, theme::kTextDim);
  bool any = false;

  // Go through every effect type. EffectType is an `enum class`; its values
  // are numbered 0, 1, 2, ... and Count is how many there are, so
  // static_cast converts the loop number into an effect type.
  for (int i = 0; i < static_cast<int>(EffectType::Count); i++) {
    const EffectType type = static_cast<EffectType>(i);
    if (!game.effects().active(type)) continue;  // Not running: skip it.
    any = true;

    // TextFormat works like printf: %s is a text, %.1f a number with one
    // decimal. Example: "  Tarnished Chip  4.2s".
    const char* text = TextFormat("  %s  %.1fs", effectName(type), game.effects().remaining(type));
    column.line(text, theme::kSmallSize, theme::kText);
  }
  if (!any) column.line("  none", theme::kSmallSize, theme::kTextDim);
}

// One line of the legend: what an item does, in a few words.
const char* itemHint(ItemType type) {
  switch (type) {
    case ItemType::Coin:           return "money for this round";
    case ItemType::Apple:          return "grow, 20 end the round";
    case ItemType::XpOrb:          return "+1% coin chance";
    case ItemType::JackpotApple:   return "spin the slot machine";
    case ItemType::SpeedUp:        return "faster";
    case ItemType::SpeedDown:      return "slower";
    case ItemType::ReverseControl: return "controls flipped";
    case ItemType::HeadInversion:  return "head and tail swap";
    case ItemType::Protection:     return "survive one crash";
    case ItemType::Portal:         return "teleports you";
    case ItemType::Magnet:         return "pulls coins in";
  }
  return "";
}

// Icon, name and hint for every item type the current rules can spawn.
void drawLegend(const Game& game, TextColumn& column) {
  // The order the items are listed in.
  static const ItemType kAllTypes[] = {
      ItemType::Coin,          ItemType::Apple,          ItemType::JackpotApple,
      ItemType::XpOrb,         ItemType::SpeedUp,        ItemType::SpeedDown,
      ItemType::ReverseControl, ItemType::HeadInversion, ItemType::Protection,
      ItemType::Portal,        ItemType::Magnet};
  const GameRules& rules = game.rules();
  const int iconSize = 18;
  const int rowHeight = 22;

  column.line("Items", theme::kTextSize, theme::kTextDim);

  // `shown` counts the rows drawn so far, which gives each row its y position.
  int shown = 0;

  // A range-based for: `type` is each element of kAllTypes in turn.
  for (ItemType type : kAllTypes) {
    // Leave out items this mode does not use (Parkour has no bets or
    // boosters). Every item except the first three counts as a booster.
    const bool isBooster = type != ItemType::Coin && type != ItemType::Apple &&
                           type != ItemType::XpOrb && type != ItemType::JackpotApple;
    if (type == ItemType::Apple && rules.applesOnMap == 0) continue;
    if (type == ItemType::JackpotApple && !rules.casino) continue;
    if (type == ItemType::XpOrb && !rules.xpOrbs) continue;
    if (isBooster && !rules.boosters) continue;

    // The item's icon, with its name and hint to the right of it.
    const int y = column.y() + shown * rowHeight;
    const Rectangle icon = {static_cast<float>(column.x()), static_cast<float>(y),
                            static_cast<float>(iconSize), static_cast<float>(iconSize)};
    drawItemIcon(type, icon);
    DrawText(TextFormat("%s: %s", itemName(type), itemHint(type)), column.x() + iconSize + 8,
             y + 1, theme::kSmallSize, theme::kText);
    shown++;
  }

  // The rows were drawn by hand, so move the column down past them.
  column.gap(shown * rowHeight);
}

}  // namespace

// Draws the whole side panel. Which parts appear depends on the rules of
// the mode: Freeplay shows the debt and the round, Parkour shows coins
// left and the time.
void drawGameHud(const Game& game, Rectangle panel, const char* title) {
  drawPanel(panel);
  TextColumn column(panel);
  const GameRules& rules = game.rules();

  column.line(title, theme::kHeadingSize, theme::kAccent);
  column.gap();

  // --- Progress ---
  if (rules.finiteCoins) {
    // Parkour: the goal is to eat every coin, so show how many are left.
    column.line(TextFormat("Coins left: %d", game.coinsLeft()), theme::kTextSize, theme::kText);
    column.line(TextFormat("Time: %.1fs", game.elapsedSeconds()), theme::kTextSize, theme::kText);
  } else {
    // The Debt: Snake Dollars won back so far, out of 1,000,000.
    // The text is built by joining std::strings with +.
    const std::string debtLine =
        "Debt: " + formatNumber(game.score()) + " / " + formatNumber(rules.goalScore);
    column.line(debtLine.c_str(), theme::kTextSize, theme::kText);

    // The bar shows the same thing as a fraction. One number is converted
    // to float first, because dividing two ints would drop the fraction.
    column.bar(static_cast<float>(game.score()) / rules.goalScore, theme::kAccent);

    // This round: the money collected but not banked yet, and how many of
    // the round's 20 apples have been eaten.
    const std::string roundLine = "Round " + std::to_string(game.roundNumber()) + ": " +
                                  formatNumber(game.roundMoney()) + "   (apple " +
                                  std::to_string(game.applesThisRound()) + " of " +
                                  std::to_string(config::kApplesPerRound) + ")";
    column.line(roundLine.c_str(), theme::kTextSize, theme::kText);
    const float roundFraction =
        static_cast<float>(game.applesThisRound()) / config::kApplesPerRound;
    column.bar(roundFraction, theme::kGood);

    // What a coin pays right now, with this round's slot machine boost if
    // there is one. A boost waiting for the next round gets its own line.
    std::string coinLine = "A coin pays " + formatNumber(game.coinValue());
    if (game.roundCoinValue() > 1.0f) {
      coinLine += TextFormat("   (x%.2f this round)", game.roundCoinValue());
    }
    column.line(coinLine.c_str(), theme::kTextSize, theme::kText);
    if (game.nextRoundCoinValue() > 1.0f) {
      column.line(TextFormat("Next round: coins pay x%.2f", game.nextRoundCoinValue()),
                  theme::kSmallSize, theme::kGood);
    }
  }

  // The snake's length, plus the Percentage in modes that have gambling.
  if (rules.casino) {
    column.line(TextFormat("Length: %d     Coin chance: %d%% each second", game.snake().length(),
                           game.percentage()),
                theme::kTextSize, theme::kText);
  } else {
    column.line(TextFormat("Length: %d", game.snake().length()), theme::kTextSize, theme::kText);
  }

  column.gap();
  drawActiveEffects(game, column);
  column.gap();
  drawLegend(game, column);

  // --- Controls, pinned to the bottom of the panel ---
  // The position is counted up from the panel's bottom edge, not taken from
  // the column, so this line stays in place however much is above it.
  const int bottom = static_cast<int>(panel.y + panel.height) - kPadding - theme::kSmallSize;
  DrawText("WASD / arrows: move    P: pause    R: restart    Esc: menu", column.x(), bottom,
           theme::kSmallSize, theme::kTextDim);
}
