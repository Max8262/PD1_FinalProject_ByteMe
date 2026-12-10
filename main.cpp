// main.cpp
// All-In Anaconda: entry point. Opens the window and runs the App each frame.
#include "app/app.h"
#include "core/random.h"
#include "raylib.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>

// In the browser the page owns the main loop and calls this once per frame.
static void runWebFrame(void* app) {
  static_cast<App*>(app)->frame();
}
#endif

int main() {
  seedRandom();

  InitWindow(App::kScreenWidth, App::kScreenHeight, "All-In Anaconda");
  SetExitKey(KEY_NULL);  // Esc goes back to the menu instead of closing the game.
  SetTargetFPS(60);

  App app;

#if defined(PLATFORM_WEB)
  emscripten_set_main_loop_arg(runWebFrame, &app, 0, 1);
#else
  while (!WindowShouldClose() && !app.wantsToQuit()) {
    app.frame();
  }
#endif

  CloseWindow();
  return 0;
}
