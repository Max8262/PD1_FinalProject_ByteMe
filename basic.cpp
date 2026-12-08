#include "raylib.h"
#include <algorithm>
#include <deque>

// ==========================================
// 1. CONFIGURATION & CONSTANTS
// ==========================================
constexpr int GRID_SIZE = 20;
constexpr int TILE_COUNT = 20;
constexpr int SCREEN_SIZE = GRID_SIZE * TILE_COUNT;
constexpr int MAX_SNAKE_LEN = TILE_COUNT * TILE_COUNT;
constexpr float TICK_INTERVAL = 0.12f;  // Seconds between movement steps

struct GridPos {
  int x;
  int y;

  bool operator==(const GridPos& other) const {
    return x == other.x && y == other.y;
  }
};

// ==========================================
// 2. GAME CLASS ARCHITECTURE
// ==========================================
class SnakeGame {
 public:
  SnakeGame() { Reset(); }

  void Reset() {
    // Initialize snake with 3 segments near the center
    snake = {
        {TILE_COUNT / 2, TILE_COUNT / 2},
        {TILE_COUNT / 2 - 1, TILE_COUNT / 2},
        {TILE_COUNT / 2 - 2, TILE_COUNT / 2}};

    velocity = {1, 0};
    nextVelocity = {1, 0};
    score = 0;
    isGameOver = false;
    hasWon = false;
    moveTimer = 0.0f;

    SpawnFood();
  }

  void Update() {
    HandleInput();

    if (isGameOver || hasWon) return;

    // Fixed-timestep accumulator for frame-rate independent movement
    moveTimer += GetFrameTime();
    if (moveTimer >= TICK_INTERVAL) {
      moveTimer -= TICK_INTERVAL;
      Step();
    }
  }

  void Draw() const {
    BeginDrawing();
    ClearBackground(BLACK);

    // Draw food
    DrawRectangle(
        food.x * GRID_SIZE,
        food.y * GRID_SIZE,
        GRID_SIZE - 2,
        GRID_SIZE - 2,
        RED);

    // Draw snake segments (head in LIME, body in DARKGREEN)
    for (size_t i = 0; i < snake.size(); ++i) {
      Color segmentColor = (i == 0) ? LIME : DARKGREEN;
      DrawRectangle(
          snake[i].x * GRID_SIZE,
          snake[i].y * GRID_SIZE,
          GRID_SIZE - 2,
          GRID_SIZE - 2,
          segmentColor);
    }

    // Draw score HUD
    DrawText(TextFormat("Score: %d", score), 10, 10, 20, WHITE);

    // Draw end-game overlay (Game Over or Victory)
    if (isGameOver || hasWon) {
      DrawOverlay();
    }

    EndDrawing();
  }

 private:
  std::deque<GridPos> snake;
  GridPos velocity{1, 0};      // Current movement direction
  GridPos nextVelocity{1, 0};  // Buffered direction to prevent 180-degree turns
  GridPos food{0, 0};
  int score = 0;
  bool isGameOver = false;
  bool hasWon = false;
  float moveTimer = 0.0f;

  void SpawnFood() {
    if (static_cast<int>(snake.size()) >= MAX_SNAKE_LEN) {
      hasWon = true;
      return;
    }

    bool validPosition = false;
    while (!validPosition) {
      food.x = GetRandomValue(0, TILE_COUNT - 1);
      food.y = GetRandomValue(0, TILE_COUNT - 1);

      // Ensure food does not overlap with any snake segment
      validPosition = std::find(snake.begin(), snake.end(), food) == snake.end();
    }
  }

  void HandleInput() {
    if (isGameOver || hasWon) {
      if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        Reset();
      }
      return;
    }

    // Buffer the next direction while blocking direct reversal
    if ((IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) && velocity.y == 0) {
      nextVelocity = {0, -1};
    } else if ((IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) && velocity.y == 0) {
      nextVelocity = {0, 1};
    } else if ((IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) && velocity.x == 0) {
      nextVelocity = {-1, 0};
    } else if ((IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) && velocity.x == 0) {
      nextVelocity = {1, 0};
    }
  }

  void Step() {
    // Apply buffered direction
    velocity = nextVelocity;

    // Calculate new head position
    GridPos newHead{
        snake.front().x + velocity.x,
        snake.front().y + velocity.y};

    // Check wall collisions
    if (newHead.x < 0 || newHead.x >= TILE_COUNT ||
        newHead.y < 0 || newHead.y >= TILE_COUNT) {
      isGameOver = true;
      return;
    }

    bool ateFood = (newHead == food);

    // Check self collisions (exclude tail if it will move out of the way)
    auto checkEnd = ateFood ? snake.end() : std::prev(snake.end());
    if (std::find(snake.begin(), checkEnd, newHead) != checkEnd) {
      isGameOver = true;
      return;
    }

    // Advance snake by pushing new head to the front
    snake.push_front(newHead);

    if (ateFood) {
      score += 10;
      SpawnFood();  // Keep tail to grow by 1 segment
    } else {
      snake.pop_back();  // Remove tail to maintain current length
    }
  }

  void DrawOverlay() const {
    DrawRectangle(0, 0, SCREEN_SIZE, SCREEN_SIZE, Fade(BLACK, 0.75f));

    const char* title = hasWon ? "YOU WIN!" : "GAME OVER";
    const char* scoreText = TextFormat("Final Score: %d", score);
    const char* promptText = "Press SPACE to Restart";

    DrawText(title, (SCREEN_SIZE - MeasureText(title, 32)) / 2, SCREEN_SIZE / 2 - 42, 32, hasWon ? GOLD : WHITE);
    DrawText(scoreText, (SCREEN_SIZE - MeasureText(scoreText, 20)) / 2, SCREEN_SIZE / 2, 20, LIGHTGRAY);
    DrawText(promptText, (SCREEN_SIZE - MeasureText(promptText, 16)) / 2, SCREEN_SIZE / 2 + 30, 16, GRAY);
  }
};

// ==========================================
// 3. MAIN ENTRY POINT
// ==========================================
int main() {
  InitWindow(SCREEN_SIZE, SCREEN_SIZE, "Snake - raylib (C++)");
  SetTargetFPS(60);

  SnakeGame game;

  while (!WindowShouldClose()) {
    game.Update();
    game.Draw();
  }

  CloseWindow();
  return 0;
}