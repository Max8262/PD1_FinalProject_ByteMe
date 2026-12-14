// main.cpp
// All-In Anaconda: entry point. Opens the window and runs the App each frame.
#include <string>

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

int main(int argc, char** argv) {
  seedRandom();

  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(App::kScreenWidth, App::kScreenHeight, "All-In Anaconda");
#if !defined(PLATFORM_WEB)
  MaximizeWindow();  // Start as big as the screen allows; F11 goes borderless.
#endif
  SetExitKey(KEY_NULL);  // Esc goes back to the menu instead of closing the game.
  SetTargetFPS(60);

  App app;
  // Developer testing: `all_in_anaconda --bot` starts a game played by the bot.
  if (argc > 1 && std::string(argv[1]) == "--bot") app.watchBot();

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
