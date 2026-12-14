#include "ui/hud.h"

#include <string>

#include "core/game_config.h"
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
  if (!any) column.line("  none", theme::kSmallSize, theme::kTextDim);
}

// 1234567 -> "1,234,567"
std::string formatNumber(int value) {
  std::string digits = std::to_string(value);
  for (int i = static_cast<int>(digits.size()) - 3; i > 0; i -= 3) digits.insert(i, ",");
  return digits;
}

// The six rungs of the Coin Value ladder as a row of boxes, with the
// player's current rung lit up.
void drawCoinValueLadder(int currentRung, TextColumn& column) {
  static const char* kLabels[kCoinValueRungs] = {"x1", "x1.5", "x2", "x3", "x5", "x8"};
  const int gap = 6;
  const int boxWidth = (column.width() - gap * (kCoinValueRungs - 1)) / kCoinValueRungs;
  const int boxHeight = 26;

  for (int rung = 0; rung < kCoinValueRungs; rung++) {
    const Rectangle box = {static_cast<float>(column.x() + rung * (boxWidth + gap)),
                           static_cast<float>(column.y()), static_cast<float>(boxWidth),
                           static_cast<float>(boxHeight)};
    const bool isCurrent = rung == currentRung;
    DrawRectangleRec(box, isCurrent ? theme::kAccent : theme::kBackground);
    DrawRectangleLinesEx(box, 1.0f, theme::kPanelBorder);
    drawTextCentered(kLabels[rung], static_cast<int>(box.x + box.width / 2),
                     static_cast<int>(box.y) + 5, theme::kSmallSize,
                     isCurrent ? theme::kBackground : theme::kTextDim);
  }
  column.gap(boxHeight + 10);
}

// One line of the legend: what an item does, in a few words.
const char* itemHint(ItemType type) {
  switch (type) {
    case ItemType::Coin:           return "score + grow";
    case ItemType::XpOrb:          return "better bet odds";
    case ItemType::Reward:         return "expand or gamble";
    case ItemType::JackpotApple:   return "place a bet";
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
  static const ItemType kAllTypes[] = {
      ItemType::Coin,          ItemType::JackpotApple,   ItemType::XpOrb,
      ItemType::Reward,        ItemType::SpeedUp,        ItemType::SpeedDown,
      ItemType::ReverseControl, ItemType::HeadInversion, ItemType::Protection,
      ItemType::Portal,        ItemType::Magnet};
  const GameRules& rules = game.rules();
  const int iconSize = 18;
  const int rowHeight = 22;

  column.line("Items", theme::kTextSize, theme::kTextDim);
  int shown = 0;
  for (ItemType type : kAllTypes) {
    const bool isBooster = type != ItemType::Coin && type != ItemType::XpOrb &&
                           type != ItemType::Reward && type != ItemType::JackpotApple;
    if (type == ItemType::JackpotApple && !rules.casino) continue;
    if (type == ItemType::Reward && !rules.rewardChoice) continue;
    if (type == ItemType::XpOrb && !rules.xpOrbs) continue;
    if (isBooster && !rules.boosters) continue;

    const int y = column.y() + shown * rowHeight;
    drawItemIcon(type, {static_cast<float>(column.x()), static_cast<float>(y),
                        static_cast<float>(iconSize), static_cast<float>(iconSize)});
    DrawText(TextFormat("%s: %s", itemName(type), itemHint(type)), column.x() + iconSize + 8,
             y + 1, theme::kSmallSize, theme::kText);
    shown++;
  }
  column.gap(shown * rowHeight);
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
    // The Debt: Snake Dollars won back so far, out of 1,000,000.
    const std::string debtLine =
        "Debt: " + formatNumber(game.score()) + " / " + formatNumber(rules.goalScore);
    column.line(debtLine.c_str(), theme::kTextSize, theme::kText);
    column.bar(static_cast<float>(game.score()) / rules.goalScore, theme::kAccent);
    const std::string coinLine = "A coin pays " + formatNumber(game.coinValue());
    column.line(coinLine.c_str(), theme::kTextSize, theme::kText);
    drawCoinValueLadder(game.coinRung(), column);
  }
  if (rules.xpOrbs) {
    column.line(TextFormat("Length: %d     VIP level: %d  (%d/%d points)", game.snake().length(),
                           game.level(), game.xp(), config::kXpPerLevel),
                theme::kTextSize, theme::kText);
  } else {
    column.line(TextFormat("Length: %d", game.snake().length()), theme::kTextSize, theme::kText);
  }

  // --- Hunger: when the bar fills up a Bouncer (corrupted block) appears ---
  if (rules.corruptedBlocks) {
    column.gap();
    column.line("Hunger  (full = a Bouncer blocks the floor)", theme::kSmallSize, theme::kTextDim);
    column.bar(game.hungerFraction(), theme::kCorrupted);
  }

  // --- Shed Skin ---
  if (rules.molting) {
    if (game.moltCooldown() > 0.0f) {
      column.line(TextFormat("[M] Shed Skin: %.0fs", game.moltCooldown()), theme::kSmallSize,
                  theme::kTextDim);
    } else {
      column.line("[M] Shed Skin: ready  (lose a third of your length, see less)", theme::kSmallSize,
                  theme::kGood);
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

  column.line("Eat a Reward, then:", theme::kSmallSize, theme::kTextDim);
  column.line("  expand your half, or", theme::kSmallSize, theme::kTextDim);
  column.line("  gamble for the jackpot.", theme::kSmallSize, theme::kTextDim);
  column.line("Crashing loses the match.", theme::kSmallSize, theme::kTextDim);

  const int bottom = static_cast<int>(panel.y + panel.height) - kPadding - 2 * theme::kSmallSize - 4;
  DrawText("WASD / arrows: move", column.x(), bottom, theme::kSmallSize, theme::kTextDim);
  DrawText("P: pause  R: restart  Esc: menu", column.x(), bottom + theme::kSmallSize + 4,
           theme::kSmallSize, theme::kTextDim);
}
