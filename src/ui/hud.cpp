#include "ui/hud.h"

#include "ui/board_view.h"
#include "ui/theme.h"
#include "ui/widgets.h"

namespace {

const int kPadding = 16;
const int kLineGap = 6;

// Writes lines of text down a panel, keeping track of the next free row.
class TextColumn {
 public:
  explicit TextColumn(Rectangle panel)
      : x_(static_cast<int>(panel.x) + kPadding),
        y_(static_cast<int>(panel.y) + kPadding),
        width_(static_cast<int>(panel.width) - 2 * kPadding) {}

  void line(const char* text, int fontSize, Color color) {
    DrawText(text, x_, y_, fontSize, color);
    y_ += fontSize + kLineGap;
  }

  void bar(float fraction, Color fill) {
    drawProgressBar({static_cast<float>(x_), static_cast<float>(y_),
                     static_cast<float>(width_), 10.0f},
                    fraction, fill);
    y_ += 10 + kLineGap;
  }

  void gap(int pixels = 10) { y_ += pixels; }

  int x() const { return x_; }
  int y() const { return y_; }
  int width() const { return width_; }

 private:
  int x_;
  int y_;
  int width_;
};

// Lists every effect that is currently running with its time left.
void drawActiveEffects(const Game& game, TextColumn& column) {
  column.line("Effects", theme::kTextSize, theme::kTextDim);
  bool any = false;
  for (int i = 0; i < static_cast<int>(EffectType::Count); i++) {
    const EffectType type = static_cast<EffectType>(i);
    if (!game.effects().active(type)) continue;
    any = true;
    column.line(TextFormat("  %s  %.1fs", effectName(type), game.effects().remaining(type)),
                theme::kSmallSize, theme::kText);
  }
  if (game.nextAppleBoosted()) {
    any = true;
    column.line("  Next apple is a sure win", theme::kSmallSize, theme::kGood);
  }
  if (!any) column.line("  none", theme::kSmallSize, theme::kTextDim);
}

// Icon + name for the item types the current rules can spawn, in two columns.
void drawLegend(const Game& game, TextColumn& column) {
  static const ItemType kAllTypes[] = {
      ItemType::Coin,           ItemType::XpOrb,         ItemType::AppleLowRisk,
      ItemType::AppleHighRisk,  ItemType::SpeedUp,       ItemType::SpeedDown,
      ItemType::ReverseControl, ItemType::HeadInversion, ItemType::Protection,
      ItemType::Portal,         ItemType::Magnet};
  const GameRules& rules = game.rules();
  const int iconSize = 20;
  const int rowHeight = 26;

  column.line("Items", theme::kTextSize, theme::kTextDim);
  int shown = 0;
  for (ItemType type : kAllTypes) {
    const bool isApple = type == ItemType::AppleLowRisk || type == ItemType::AppleHighRisk;
    const bool isBooster = type != ItemType::Coin && type != ItemType::XpOrb && !isApple;
    if (isApple && !rules.chanceApples) continue;
    if (type == ItemType::XpOrb && !rules.xpOrbs) continue;
    if (isBooster && !rules.boosters) continue;

    const int x = column.x() + (shown % 2) * (column.width() / 2);
    const int y = column.y() + (shown / 2) * rowHeight;
    drawItemIcon(type, {static_cast<float>(x), static_cast<float>(y),
                        static_cast<float>(iconSize), static_cast<float>(iconSize)});
    DrawText(itemName(type), x + iconSize + 8, y + 2, theme::kSmallSize, theme::kText);
    shown++;
  }
  column.gap(((shown + 1) / 2) * rowHeight);
}

}  // namespace

void drawGameHud(const Game& game, Rectangle panel, const char* title) {
  drawPanel(panel);
  TextColumn column(panel);
  const GameRules& rules = game.rules();

  column.line(title, theme::kHeadingSize, theme::kAccent);
  column.gap();

  // --- Progress ---
  if (rules.finiteCoins) {
    column.line(TextFormat("Coins left: %d", game.coinsLeft()), theme::kTextSize, theme::kText);
    column.line(TextFormat("Time: %.1fs", game.elapsedSeconds()), theme::kTextSize, theme::kText);
  } else {
    column.line(TextFormat("Score: %d / %d", game.score(), rules.goalScore), theme::kTextSize,
                theme::kText);
    column.bar(static_cast<float>(game.score()) / rules.goalScore, theme::kAccent);
    column.line(TextFormat("Coin value: %d", game.coinValue()), theme::kTextSize, theme::kText);
  }
  column.line(TextFormat("Length: %d", game.snake().length()), theme::kTextSize, theme::kText);
  if (rules.xpOrbs) {
    column.line(TextFormat("Level: %d   (XP %d)", game.level(), game.xp()), theme::kTextSize,
                theme::kText);
  }

  // --- Hunger: when the bar fills up a corrupted block appears ---
  if (rules.corruptedBlocks) {
    column.gap();
    column.line("Hunger", theme::kSmallSize, theme::kTextDim);
    column.bar(game.hungerFraction(), theme::kCorrupted);
  }

  // --- Special moves ---
  if (rules.specialMoves) {
    column.gap();
    if (game.moltCooldown() > 0.0f) {
      column.line(TextFormat("[M] Molt: %.0fs", game.moltCooldown()), theme::kSmallSize,
                  theme::kTextDim);
    } else {
      column.line("[M] Molt: ready", theme::kSmallSize, theme::kGood);
    }
    if (game.canSacrifice()) {
      column.line(TextFormat("[G] Gamble %d segments", game.sacrificeStake()),
                  theme::kSmallSize, theme::kGood);
    } else {
      column.line("[G] Gamble: snake too short", theme::kSmallSize, theme::kTextDim);
    }
  }

  column.gap();
  drawActiveEffects(game, column);
  column.gap();
  drawLegend(game, column);

  // --- Controls, pinned to the bottom of the panel ---
  const int bottom = static_cast<int>(panel.y + panel.height) - kPadding - theme::kSmallSize;
  DrawText("WASD / arrows: move    P: pause    R: restart    Esc: menu", column.x(), bottom,
           theme::kSmallSize, theme::kTextDim);
}

void drawCompHud(const CompMatch& match, Rectangle panel) {
  drawPanel(panel);
  TextColumn column(panel);
  const Game& player = match.playerGame();
  const Game& bot = match.botGame();
  const int goal = player.rules().goalScore;

  column.line("Comp Mode", theme::kHeadingSize, theme::kAccent);
  column.line(TextFormat("First to %d points", goal), theme::kSmallSize, theme::kTextDim);
  column.gap();

  column.line(TextFormat("You: %d", player.score()), theme::kTextSize, theme::kGood);
  column.bar(static_cast<float>(player.score()) / goal, theme::kGood);
  column.line(TextFormat("Bot: %d", bot.score()), theme::kTextSize, theme::kBad);
  column.bar(static_cast<float>(bot.score()) / goal, theme::kBad);
  column.gap();

  column.line(TextFormat("Jackpot: %d", match.jackpot()), theme::kHeadingSize, theme::kAccent);
  column.gap();
  drawLegend(player, column);
  column.gap();

  column.line("Eat an apple, then:", theme::kSmallSize, theme::kTextDim);
  column.line("  expand your half, or", theme::kSmallSize, theme::kTextDim);
  column.line("  gamble for the jackpot.", theme::kSmallSize, theme::kTextDim);
  column.line("Crashing loses the match.", theme::kSmallSize, theme::kTextDim);

  const int bottom = static_cast<int>(panel.y + panel.height) - kPadding - 2 * theme::kSmallSize - 4;
  DrawText("WASD / arrows: move", column.x(), bottom, theme::kSmallSize, theme::kTextDim);
  DrawText("P: pause  R: restart  Esc: menu", column.x(), bottom + theme::kSmallSize + 4,
           theme::kSmallSize, theme::kTextDim);
}
