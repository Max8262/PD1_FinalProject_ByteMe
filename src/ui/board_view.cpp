// board_view.cpp
// <AI assisted>
// Draws the playfield: the map's cells, the items, the snake and the
// announcement text. The game only knows grid cells such as (3, 5); this file
// works out where each cell is on screen and draws it.
#include "ui/board_view.h"

#include <algorithm>
#include <cmath>

#include "core/game_config.h"
#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file. These are
// helpers for the functions further down that board_view.h declares.
namespace {

// Colour and one-character label for each item type.
struct ItemStyle {
  Color color;
  const char* glyph;
};

// Looks up how an item is drawn: the colour of its circle and the character
// on it. `enum class` values are written with their type, as ItemType::Coin.
// Each `return {colour, letter}` fills in the two members of an ItemStyle.
ItemStyle itemStyle(ItemType type) {
  switch (type) {
    case ItemType::Coin:           return {{255, 205, 60, 255}, "$"};
    case ItemType::Apple:          return {{120, 220, 110, 255}, "a"};
    case ItemType::JackpotApple:   return {{235, 70, 70, 255}, "J"};
    case ItemType::SpeedUp:        return {{255, 150, 50, 255}, ">"};
    case ItemType::SpeedDown:      return {{110, 140, 230, 255}, "<"};
    case ItemType::ReverseControl: return {{230, 110, 210, 255}, "R"};
    case ItemType::HeadInversion:  return {{200, 200, 210, 255}, "I"};
    case ItemType::Protection:     return {{90, 220, 255, 255}, "+"};
    case ItemType::Portal:         return {{170, 110, 255, 255}, "O"};
    case ItemType::Magnet:         return {{240, 240, 110, 255}, "M"};
  }
  // Only reached if a new item type is added and forgotten above.
  return {WHITE, "?"};
}

// Draws the snake: one square per body segment, then the eyes on the head
// and an outline while the snake is protected.
void drawSnake(const Game& game, const BoardLayout& layout) {
  // `const Snake&` is a reference: another name for the game's snake, so it
  // is not copied.
  const Snake& snake = game.snake();
  const int length = snake.length();

  // Invincible snakes blink between their colour and white. GetTime is the
  // number of seconds since the window opened; fmod gives the remainder after
  // dividing by 0.3, so the snake is white for the first half of every 0.3 s.
  const bool invincible = game.effects().active(EffectType::Invincible);
  const bool blink = invincible && std::fmod(GetTime(), 0.3) < 0.15;

  // Tail first, so the head is drawn on top of stacked segments.
  // Segment 0 is the head and segment length - 1 is the tail.
  for (int i = length - 1; i >= 0; i--) {
    // Each segment is drawn 1 pixel smaller on every side, which leaves a
    // thin gap between segments.
    const Rectangle cell = cellRectangle(layout, snake.body()[i]);
    const Rectangle inset = {cell.x + 1, cell.y + 1, cell.width - 2, cell.height - 2};

    // The body fades from bright green at the neck to darker at the tail.
    // `fade` goes from 0 at the head to 1 at the tail. A snake of length 1
    // is skipped to avoid dividing by zero.
    float fade = 0.0f;
    if (length > 1) fade = static_cast<float>(i) / (length - 1);

    // A colour part must be a number from 0 to 255 (an unsigned char), so
    // the calculated green value is converted with static_cast.
    const unsigned char green = static_cast<unsigned char>(200 - 90 * fade);
    Color color = {40, green, 80, 255};
    if (i == 0) color = theme::snakeHeadColor;
    if (blink) color = WHITE;
    DrawRectangleRec(inset, color);
  }

  // Head details: two eyes on the side the snake is facing.
  // `facing` is the direction as a step on the grid, for example (1, 0) for
  // right or (0, -1) for up.
  const Rectangle head = cellRectangle(layout, snake.head());
  const Vec2i facing = toVector(snake.direction());
  const float centerX = head.x + head.width / 2;
  const float centerY = head.y + head.height / 2;
  const float forward = head.width * 0.22f;   // How far the eyes sit towards the front.
  const float sideways = head.width * 0.2f;   // How far each eye sits from the middle line.
  const float eyeRadius = std::max(1.0f, head.width * 0.09f);  // At least 1 pixel.

  // The loop runs twice: side is -1 for one eye and +1 for the other.
  for (int side = -1; side <= 1; side += 2) {
    // Start at the centre, move forward, then move to one side.
    // Sideways is the facing vector turned by 90 degrees: (x, y) -> (-y, x).
    const float eyeX = centerX + facing.x * forward - facing.y * sideways * side;
    const float eyeY = centerY + facing.y * forward + facing.x * sideways * side;
    DrawCircleV({eyeX, eyeY}, eyeRadius, theme::snakeEyeColor);
  }

  // A blue outline round the head shows the Tarnished Chip protection.
  if (game.effects().active(EffectType::Protection)) {
    DrawRectangleLinesEx(head, 2.0f, theme::shieldColor);
  }
}

// While effects are running, the board gets a thick coloured frame: one
// ring per active effect, each in that effect's colour. It can be seen
// without looking away from the snake. The rings are drawn just outside
// the board, so they never cover a cell.
void drawEffectFrames(const Game& game, Rectangle area) {
  const float thickness = 6.0f;
  Rectangle frame = area;
  int rings = 0;

  // Go through every effect type; see hud.cpp for how this loop works.
  for (int i = 0; i < static_cast<int>(EffectType::Count); i++) {
    const EffectType type = static_cast<EffectType>(i);
    if (!game.effects().active(type)) continue;

    // Each ring is one step bigger than the last. There is room for three
    // round the board; more effects than that at once are very rare.
    if (rings >= 3) break;
    frame.x -= thickness;
    frame.y -= thickness;
    frame.width += 2 * thickness;
    frame.height += 2 * thickness;
    DrawRectangleLinesEx(frame, thickness, effectColor(type));
    rings++;
  }
}

// Shows the game's latest message (for example "SPEED UP!") as big text
// over the middle of the board. It fades out while it is on screen.
void drawAnnouncement(const Game& game, Rectangle area) {
  if (!game.hasAnnouncement()) return;

  // The message is a std::string; c_str() gives the C-style text raylib wants.
  const char* text = game.announcement().c_str();

  // Start with very large text and shrink it until the message fits across
  // the board. MeasureText gives the width in pixels the text will have.
  int fontSize = 84;
  const int maxWidth = static_cast<int>(area.width) - 40;
  while (fontSize > 24 && MeasureText(text, fontSize) > maxWidth) fontSize -= 4;

  // The older the message, the more see-through it is: fully solid when new,
  // gone when its time is up.
  float strength = 1.0f - game.announcementAge() / config::announcementDuration;
  if (strength < 0.0f) strength = 0.0f;

  const int centerX = static_cast<int>(area.x + area.width / 2);
  const int y = static_cast<int>(area.y + area.height / 2) - fontSize / 2;

  // A black copy a few pixels down and right works as a shadow, so the text
  // can be read on top of anything. Fade makes a colour see-through.
  drawTextCentered(text, centerX + 4, y + 4, fontSize, Fade(BLACK, strength));
  drawTextCentered(text, centerX, y, fontSize, Fade(theme::accentColor, strength));
}

}  // namespace

// The colour that stands for each effect, on the frame round the board and
// on its countdown bar in the side panel.
Color effectColor(EffectType type) {
  switch (type) {
    case EffectType::SpeedUp:        return {255, 150, 50, 255};   // Orange, like Hot Streak.
    case EffectType::SpeedDown:      return {110, 140, 230, 255};  // Blue, like Cold Feet.
    case EffectType::ReverseControl: return {230, 110, 210, 255};  // Pink, like Crooked Dealer.
    case EffectType::Protection:     return {90, 220, 255, 255};   // Cyan, like Tarnished Chip.
    case EffectType::Invincible:     return {255, 255, 255, 255};  // White.
    case EffectType::Magnet:         return {240, 240, 110, 255};  // Yellow, like Chip Magnet.
    case EffectType::Count:          break;                        // Not a real effect.
  }
  return WHITE;
}

// Works out how big one cell can be so the whole map fits in `area`, and
// where the map's top-left corner goes so it ends up centred.
BoardLayout computeBoardLayout(const GameMap& map, Rectangle area) {
  BoardLayout layout;

  // The cell size that would fit across, and the one that would fit down.
  // max(1, ...) avoids dividing by zero for an empty map.
  const int fitWidth = static_cast<int>(area.width) / std::max(1, map.width());
  const int fitHeight = static_cast<int>(area.height) / std::max(1, map.height());

  // Use the smaller one so the map fits both ways, but never below 2 pixels.
  layout.cellSize = std::max(2, std::min(fitWidth, fitHeight));

  // Split the space that is left over evenly on both sides.
  const int mapPixelWidth = layout.cellSize * map.width();
  const int mapPixelHeight = layout.cellSize * map.height();
  layout.originX = static_cast<int>(area.x + (area.width - mapPixelWidth) / 2);
  layout.originY = static_cast<int>(area.y + (area.height - mapPixelHeight) / 2);
  return layout;
}

// Turns a grid cell into its square on screen: start at the map's corner and
// move `cellSize` pixels for every cell. A Rectangle is {x, y, width, height}
// in float, so the int values are converted.
Rectangle cellRectangle(const BoardLayout& layout, Vec2i cell) {
  const float x = static_cast<float>(layout.originX + cell.x * layout.cellSize);
  const float y = static_cast<float>(layout.originY + cell.y * layout.cellSize);
  const float size = static_cast<float>(layout.cellSize);
  return {x, y, size, size};
}

// The opposite of cellRectangle: turns a screen point (the mouse) into a grid
// cell. The map maker uses it to know which cell is being painted.
bool cellAtPoint(const BoardLayout& layout, const GameMap& map, Vector2 point, Vec2i& outCell) {
  // Left of or above the map: not on it.
  if (point.x < layout.originX || point.y < layout.originY) return false;

  // Distance from the map's corner divided by the cell size. Dividing two
  // ints drops the fraction, which gives the cell number.
  const int column = static_cast<int>(point.x - layout.originX) / layout.cellSize;
  const int row = static_cast<int>(point.y - layout.originY) / layout.cellSize;
  const Vec2i cell = {column, row};

  // Right of or below the map: not on it either.
  if (!map.inBounds(cell)) return false;
  outCell = cell;
  return true;
}

// Draws every cell of the map as a coloured square.
void drawMapCells(const GameMap& map, const BoardLayout& layout) {
  for (int y = 0; y < map.height(); y++) {
    for (int x = 0; x < map.width(); x++) {
      const Rectangle cell = cellRectangle(layout, {x, y});
      switch (map.at({x, y})) {
        case Cell::Void:
          break;  // Empty space: the background shows through.
        case Cell::Floor:
          // Checkerboard so movement is easy to read: cells where x + y is
          // even get the light colour, the others the dark one.
          if ((x + y) % 2 == 0) {
            DrawRectangleRec(cell, theme::floorLightColor);
          } else {
            DrawRectangleRec(cell, theme::floorDarkColor);
          }
          break;
      }
    }
  }
}

// Draws an item as a coloured circle with a character on it.
void drawItemIcon(ItemType type, Rectangle cell) {
  // The circle sits in the middle of the cell and is a bit smaller than it.
  const ItemStyle style = itemStyle(type);
  const Vector2 center = {cell.x + cell.width / 2, cell.y + cell.height / 2};
  DrawCircleV(center, cell.width * 0.42f, style.color);

  // The letter is only readable when the cell is big enough.
  const int fontSize = static_cast<int>(cell.width * 0.6f);
  if (fontSize >= 8) {
    // Moving up by half the font size centres the letter vertically.
    drawTextCentered(style.glyph, static_cast<int>(center.x),
                     static_cast<int>(center.y) - fontSize / 2, fontSize, theme::backgroundColor);
  }
}

// Draws a whole game. The order matters: things drawn later cover things
// drawn earlier.
void drawBoard(const Game& game, Rectangle area) {
  const BoardLayout layout = computeBoardLayout(game.map(), area);

  drawMapCells(game.map(), layout);

  // A range-based for: `item` is each item on the map in turn. `const Item&`
  // means it is read in place, without making a copy.
  for (const Item& item : game.items()) {
    drawItemIcon(item.type, cellRectangle(layout, item.position));
  }
  drawSnake(game, layout);
  drawEffectFrames(game, area);
  drawAnnouncement(game, area);
}
