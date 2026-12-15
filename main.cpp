// main.cpp
// All-In Anaconda: the entry point. It opens the window, creates the App
// (src/app) and then calls App::frame() once per frame until the player quits.
#include <string>

#include "app/app.h"
#include "core/random.h"
#include "raylib.h"

// The game can also be built to run in a web browser (with Emscripten). The
// build sets PLATFORM_WEB in that case. Code between #if defined(PLATFORM_WEB)
// and #endif is only compiled for the browser version; the desktop version
// never sees it.
#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>

// In the browser the page owns the main loop and calls this once per frame.
// The browser can only pass us a plain `void*` pointer, so static_cast turns
// it back into the App pointer we gave it in main().
static void runWebFrame(void* app) {
  static_cast<App*>(app)->frame();
}
#endif

// argc is the number of words on the command line and argv holds the words.
// argv[0] is the program name, so argv[1] is the first option.
int main(int argc, char** argv) {
  // Start the random number generator, so every run is different.
  seedRandom();

  // Open a window the player can resize. The flag must be set before
  // InitWindow.
  SetConfigFlags(FLAG_WINDOW_RESIZABLE);
  InitWindow(App::screenWidth, App::screenHeight, "All-In Anaconda");
#if !defined(PLATFORM_WEB)
  MaximizeWindow();  // Start as big as the screen allows; F11 goes borderless.
#endif
  SetExitKey(KEY_NULL);  // Esc goes back to the menu instead of closing the game.
  SetTargetFPS(60);      // raylib waits at the end of each frame to hold 60 per second.
  InitAudioDevice();     // Turn the sound on. It must happen before any sound is loaded.
  SetMasterVolume(0.7f);  // Everything (music and sound effects) plays at 70% loudness.

  // The App is created after the window and the audio device, because it
  // uses raylib to load its sounds.
  App app;
  // Developer testing: `all_in_anaconda --bot` starts a game played by the bot.
  // argv[1] is a C string, so it is turned into a std::string to compare with ==.
  if (argc > 1 && std::string(argv[1]) == "--bot") app.watchBot();

#if defined(PLATFORM_WEB)
  // Browser: hand our frame function to the page, which calls it every frame.
  emscripten_set_main_loop_arg(runWebFrame, &app, 0, 1);
#else
  // Desktop: the game loop. It runs until the window's close button is
  // pressed or the player picks Quit in the menu.
  while (!WindowShouldClose() && !app.wantsToQuit()) {
    app.frame();
  }
#endif

  app.unloadSounds();  // Free the sounds first, then turn the sound off.
  CloseAudioDevice();
  CloseWindow();
  return 0;
}
