// app.h
// The application: owns the current screen (menu, map maker, a game) and
// connects keyboard input to the game logic and the game logic to the UI.
#pragma once

#include <memory>

#include "core/auto_player.h"
#include "core/game.h"
#include "raylib.h"
#include "ui/map_editor.h"

class App {
 public:
  // The size the screens are laid out for. The window can be any size; the
  // picture is scaled to fit it (see App::frame).
  static constexpr int kScreenWidth = 1280;
  static constexpr int kScreenHeight = 720;

  App();

  // Runs one frame: input, simulation and drawing.
  void frame();

  bool wantsToQuit() const { return wantsToQuit_; }

  // Developer testing: skips the menu and starts a Freeplay game played by
  // the bot (`all_in_anaconda --bot`). Players never see this.
  void watchBot();

 private:
  enum class Screen { MainMenu, MapEditor, Solo };

  // Starting games
  void startFreeplay();
  void startParkour(int level);
  void restartSolo();
  void beginCountdown();
  bool isCountingDown(float dt);

  // One function per screen: handle input, update, draw.
  void runMainMenu();
  void runMapEditor();
  void runSolo(float dt);

  void updateSolo(float dt);
  void updateSoloWithBot(float dt);
  void updateBotKeys();
  void drawBotBanner(Rectangle area) const;
  void drawSolo();
  void drawBetMenu();
  void drawStory(Rectangle panel) const;

  Screen screen_ = Screen::MainMenu;
  bool wantsToQuit_ = false;
  bool paused_ = false;
  float startCountdown_ = 0.0f;  // "Get ready" time left before the snake moves.

  GameMap customMap_;  // The map Freeplay is played on; edited in the map maker.
  MapEditor editor_;

  std::unique_ptr<Game> game_;        // Freeplay or Parkour game in progress.
  bool soloIsParkour_ = false;
  int parkourLevel_ = 0;

  // Developer testing: the bot presses the keys instead of the player.
  // Only reachable when the game was started with --bot.
  bool developerMode_ = false;
  AutoPlayer bot_;
  bool botPlaying_ = false;
  int botSpeed_ = 1;  // Game frames simulated per drawn frame.
};
