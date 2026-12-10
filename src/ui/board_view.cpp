#include "ui/board_view.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "core/game_config.h"
#include "ui/theme.h"
#include "ui/widgets.h"

namespace {

// Colour and one-character label for each item type.
struct ItemStyle {
  Color color;
  const char* glyph;
};

ItemStyle itemStyle(ItemType type) {
  switch (type) {
    case ItemType::Coin:           return {{255, 205, 60, 255}, "$"};
    case ItemType::XpOrb:          return {{120, 200, 255, 255}, "x"};
    case ItemType::AppleLowRisk:   return {{120, 220, 110, 255}, "a"};
    case ItemType::AppleHighRisk:  return {{235, 70, 70, 255}, "A"};
    case ItemType::SpeedUp:        return {{255, 150, 50, 255}, ">"};
    case ItemType::SpeedDown:      return {{110, 140, 230, 255}, "<"};
    case ItemType::ReverseControl: return {{230, 110, 210, 255}, "R"};
    case ItemType::HeadInversion:  return {{200, 200, 210, 255}, "I"};
    case ItemType::Protection:     return {{90, 220, 255, 255}, "+"};
    case ItemType::Portal:         return {{170, 110, 255, 255}, "O"};
    case ItemType::Magnet:         return {{240, 240, 110, 255}, "M"};
  }
  return {WHITE, "?"};
}

void drawSnake(const Game& game, const BoardLayout& layout) {
  const Snake& snake = game.snake();
  const int length = snake.length();

  // Invincible snakes blink between their colour and white.
  const bool invincible = game.effects().active(EffectType::Invincible);
  const bool blink = invincible && std::fmod(GetTime(), 0.3) < 0.15;

  // Tail first, so the head is drawn on top of stacked segments.
  for (int i = length - 1; i >= 0; i--) {
    const Rectangle cell = cellRectangle(layout, snake.body()[i]);
    const Rectangle inset = {cell.x + 1, cell.y + 1, cell.width - 2, cell.height - 2};

    // The body fades from bright green at the neck to darker at the tail.
    const float fade = length > 1 ? static_cast<float>(i) / (length - 1) : 0.0f;
    Color color = {40, static_cast<unsigned char>(200 - 90 * fade), 80, 255};
    if (i == 0) color = theme::kSnakeHead;
    if (blink) color = WHITE;
    DrawRectangleRec(inset, color);
  }

  // Head details: two eyes on the side the snake is facing.
  const Rectangle head = cellRectangle(layout, snake.head());
  const Vec2i facing = toVector(snake.direction());
  const float centerX = head.x + head.width / 2;
  const float centerY = head.y + head.height / 2;
  const float forward = head.width * 0.22f;
  const float sideways = head.width * 0.2f;
  const float eyeRadius = std::max(1.0f, head.width * 0.09f);
  for (int side = -1; side <= 1; side += 2) {
    // Sideways is the facing vector turned by 90 degrees: (x, y) -> (-y, x).
    const float eyeX = centerX + facing.x * forward - facing.y * sideways * side;
    const float eyeY = centerY + facing.y * forward + facing.x * sideways * side;
    DrawCircleV({eyeX, eyeY}, eyeRadius, theme::kSnakeEye);
  }

  if (game.effects().active(EffectType::Protection)) {
    DrawRectangleLinesEx(head, 2.0f, theme::kShield);
  }
}

// Cloudy-eye period: hide everything further than a few cells from the head.
void drawFog(const Game& game, const BoardLayout& layout) {
  const Vec2i head = game.snake().head();
  for (int y = 0; y < game.map().height(); y++) {
    for (int x = 0; x < game.map().width(); x++) {
      const int distance = std::max(std::abs(x - head.x), std::abs(y - head.y));
      if (distance > config::kFogRadius) {
        DrawRectangleRec(cellRectangle(layout, {x, y}), theme::kFog);
      }
    }
  }
}

void drawAnnouncement(const Game& game, Rectangle area) {
  if (!game.hasAnnouncement()) return;
  const char* text = game.announcement().c_str();
  const int textWidth = MeasureText(text, theme::kTextSize);
  const int centerX = static_cast<int>(area.x + area.width / 2);
  const int y = static_cast<int>(area.y) + 8;

  const Rectangle strip = {static_cast<float>(centerX - textWidth / 2 - 12),
                           static_cast<float>(y - 6), static_cast<float>(textWidth + 24),
                           static_cast<float>(theme::kTextSize + 12)};
  DrawRectangleRec(strip, Fade(BLACK, 0.75f));
  drawTextCentered(text, centerX, y, theme::kTextSize, theme::kAccent);
}

}  // namespace

BoardLayout computeBoardLayout(const GameMap& map, Rectangle area) {
  BoardLayout layout;
  const int fitWidth = static_cast<int>(area.width) / std::max(1, map.width());
  const int fitHeight = static_cast<int>(area.height) / std::max(1, map.height());
  layout.cellSize = std::max(2, std::min(fitWidth, fitHeight));
  layout.originX = static_cast<int>(area.x + (area.width - layout.cellSize * map.width()) / 2);
  layout.originY = static_cast<int>(area.y + (area.height - layout.cellSize * map.height()) / 2);
  return layout;
}

Rectangle cellRectangle(const BoardLayout& layout, Vec2i cell) {
  return {static_cast<float>(layout.originX + cell.x * layout.cellSize),
          static_cast<float>(layout.originY + cell.y * layout.cellSize),
          static_cast<float>(layout.cellSize), static_cast<float>(layout.cellSize)};
}

bool cellAtPoint(const BoardLayout& layout, const GameMap& map, Vector2 point, Vec2i& outCell) {
  if (point.x < layout.originX || point.y < layout.originY) return false;
  const Vec2i cell = {static_cast<int>(point.x - layout.originX) / layout.cellSize,
                      static_cast<int>(point.y - layout.originY) / layout.cellSize};
  if (!map.inBounds(cell)) return false;
  outCell = cell;
  return true;
}

void drawMapCells(const GameMap& map, const BoardLayout& layout) {
  for (int y = 0; y < map.height(); y++) {
    for (int x = 0; x < map.width(); x++) {
      const Rectangle cell = cellRectangle(layout, {x, y});
      switch (map.at({x, y})) {
        case Cell::Void:
          break;  // Empty space: the background shows through.
        case Cell::Floor:
          // Checkerboard so movement is easy to read.
          DrawRectangleRec(cell, (x + y) % 2 == 0 ? theme::kFloorLight : theme::kFloorDark);
          break;
        case Cell::Wall:
          DrawRectangleRec(cell, theme::kWall);
          break;
        case Cell::Corrupted: {
          DrawRectangleRec(cell, theme::kCorrupted);
          const float inset = cell.width * 0.25f;
          DrawRectangleRec({cell.x + inset, cell.y + inset, cell.width - 2 * inset,
                            cell.height - 2 * inset},
                           theme::kCorruptedCore);
          break;
        }
      }
    }
  }
}

void drawItemIcon(ItemType type, Rectangle cell) {
  const ItemStyle style = itemStyle(type);
  const Vector2 center = {cell.x + cell.width / 2, cell.y + cell.height / 2};
  DrawCircleV(center, cell.width * 0.42f, style.color);

  // The letter is only readable when the cell is big enough.
  const int fontSize = static_cast<int>(cell.width * 0.6f);
  if (fontSize >= 8) {
    drawTextCentered(style.glyph, static_cast<int>(center.x),
                     static_cast<int>(center.y) - fontSize / 2, fontSize, theme::kBackground);
  }
}

void drawBoard(const Game& game, Rectangle area) {
  const BoardLayout layout = computeBoardLayout(game.map(), area);

  drawMapCells(game.map(), layout);
  for (const Item& item : game.items()) {
    drawItemIcon(item.type, cellRectangle(layout, item.position));
  }
  if (game.effects().active(EffectType::CloudyEye)) drawFog(game, layout);
  drawSnake(game, layout);  // After the fog: the snake itself stays visible.
  drawAnnouncement(game, area);
}
