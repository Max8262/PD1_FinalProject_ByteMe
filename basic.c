#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
  #include <conio.h>
  #include <windows.h>
#else
  #include <sys/select.h>
  #include <termios.h>
  #include <unistd.h>
#endif

// ==========================================
// 1. CONFIGURATION & CONSTANTS
// ==========================================
#define WIDTH 20
#define HEIGHT 20
#define MAX_SNAKE_LEN (WIDTH * HEIGHT)
#define TICK_MS 120

// ==========================================
// 2. DATA STRUCTURES & GAME STATE
// ==========================================
typedef struct {
  int x;
  int y;
} Point;

Point snake[MAX_SNAKE_LEN];
int snakeLen = 0;
Point velocity = {1, 0};      // Current movement direction
Point nextVelocity = {1, 0};  // Buffered direction to prevent 180-degree turns
Point food = {0, 0};
int score = 0;
bool isGameOver = false;

// ==========================================
// 3. PLATFORM ABSTRACTION (TERMINAL & TIMING)
// ==========================================
#ifndef _WIN32
static struct termios origTermios;

void resetTerminal(void) {
  tcsetattr(STDIN_FILENO, TCSANOW, &origTermios);
  printf("\033[?25h");  // Restore cursor visibility
}

void initTerminal(void) {
  tcgetattr(STDIN_FILENO, &origTermios);
  atexit(resetTerminal);

  struct termios raw = origTermios;
  raw.c_lflag &= ~(ICANON | ECHO);  // Disable line buffering and key echo
  tcsetattr(STDIN_FILENO, TCSANOW, &raw);
  printf("\033[?25l");  // Hide cursor
}

int kbhit(void) {
  struct timeval tv = {0, 0};
  fd_set fds;
  FD_ZERO(&fds);
  FD_SET(STDIN_FILENO, &fds);
  return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

char readKey(void) {
  char c = 0;
  if (read(STDIN_FILENO, &c, 1) < 0) return 0;
  return c;
}

void sleepMs(int ms) {
  usleep(ms * 1000);
}
#else
void resetTerminal(void) {
  printf("\033[?25h");
}

void initTerminal(void) {
  atexit(resetTerminal);
  printf("\033[?25l");
}

int kbhit(void) {
  return _kbhit();
}

char readKey(void) {
  return (char)_getch();
}

void sleepMs(int ms) {
  Sleep(ms);
}
#endif

// ==========================================
// 4. INITIALIZATION
// ==========================================
void spawnFood(void) {
  bool validPosition = false;
  while (!validPosition) {
    food.x = rand() % WIDTH;
    food.y = rand() % HEIGHT;

    // Ensure food does not spawn on top of the snake
    validPosition = true;
    for (int i = 0; i < snakeLen; i++) {
      if (snake[i].x == food.x && snake[i].y == food.y) {
        validPosition = false;
        break;
      }
    }
  }
}

void initGame(void) {
  // Initialize snake with 3 segments near the center
  snakeLen = 3;
  snake[0] = (Point){WIDTH / 2, HEIGHT / 2};
  snake[1] = (Point){WIDTH / 2 - 1, HEIGHT / 2};
  snake[2] = (Point){WIDTH / 2 - 2, HEIGHT / 2};

  velocity = (Point){1, 0};
  nextVelocity = (Point){1, 0};
  score = 0;
  isGameOver = false;

  spawnFood();
  printf("\033[2J");  // Clear screen once at start
}

// ==========================================
// 5. INPUT HANDLING
// ==========================================
void processInput(void) {
  while (kbhit()) {
    char key = readKey();
    switch (key) {
      case 'w':
      case 'W':
        if (velocity.y == 0) nextVelocity = (Point){0, -1};
        break;
      case 's':
      case 'S':
        if (velocity.y == 0) nextVelocity = (Point){0, 1};
        break;
      case 'a':
      case 'A':
        if (velocity.x == 0) nextVelocity = (Point){-1, 0};
        break;
      case 'd':
      case 'D':
        if (velocity.x == 0) nextVelocity = (Point){1, 0};
        break;
      case 'q':
      case 'Q':
        isGameOver = true;
        break;
    }
  }
}

// ==========================================
// 6. LOGIC UPDATE
// ==========================================
void update(void) {
  // Apply buffered direction
  velocity = nextVelocity;

  // Calculate new head position
  Point newHead = {
      snake[0].x + velocity.x,
      snake[0].y + velocity.y};

  // Check wall collisions
  if (newHead.x < 0 || newHead.x >= WIDTH ||
      newHead.y < 0 || newHead.y >= HEIGHT) {
    isGameOver = true;
    return;
  }

  bool ateFood = (newHead.x == food.x && newHead.y == food.y);

  // Check self collisions (skip tail if it is about to move away)
  int checkLimit = ateFood ? snakeLen : snakeLen - 1;
  for (int i = 0; i < checkLimit; i++) {
    if (snake[i].x == newHead.x && snake[i].y == newHead.y) {
      isGameOver = true;
      return;
    }
  }

  // Shift body segments forward
  int moveLimit = (ateFood && snakeLen < MAX_SNAKE_LEN) ? snakeLen : snakeLen - 1;
  for (int i = moveLimit; i > 0; i--) {
    snake[i] = snake[i - 1];
  }
  snake[0] = newHead;

  // Grow snake and spawn new food if eaten
  if (ateFood) {
    if (snakeLen < MAX_SNAKE_LEN) snakeLen++;
    score += 10;
    spawnFood();
  }
}

// ==========================================
// 7. RENDERING
// ==========================================
void render(void) {
  // Move cursor to top-left to overwrite frame without flickering
  printf("\033[H");

  // Top border
  for (int x = 0; x < WIDTH + 2; x++) putchar('#');
  putchar('\n');

  // Playfield rows
  for (int y = 0; y < HEIGHT; y++) {
    putchar('#');
    for (int x = 0; x < WIDTH; x++) {
      if (x == food.x && y == food.y) {
        putchar('*');
      } else {
        char cell = ' ';
        for (int i = 0; i < snakeLen; i++) {
          if (snake[i].x == x && snake[i].y == y) {
            cell = (i == 0) ? '@' : 'o';  // '@' for head, 'o' for body
            break;
          }
        }
        putchar(cell);
      }
    }
    printf("#\n");
  }

  // Bottom border & HUD
  for (int x = 0; x < WIDTH + 2; x++) putchar('#');
  printf("\nScore: %d | Controls: WASD | Quit: Q\n", score);
  fflush(stdout);
}

// ==========================================
// 8. MAIN GAME LOOP
// ==========================================
int main(void) {
  srand((unsigned int)time(NULL));
  initTerminal();
  initGame();

  while (!isGameOver) {
    processInput();
    update();
    if (!isGameOver) {
      render();
      sleepMs(TICK_MS);
    }
  }

  printf("\nGAME OVER! Final Score: %d\n", score);
  return 0;
}