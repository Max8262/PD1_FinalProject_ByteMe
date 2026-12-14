// app.h
// The application: owns the current screen (menu, map maker, a game) and
// connects keyboard input to the game logic and the game logic to the UI.
#pragma once

#include <memory>

#include "core/comp_match.h"
#include "core/game.h"
#include "raylib.h"
#include "ui/map_editor.h"

class App {
 public:
  static constexpr int kScreenWidth = 1280;
  static constexpr int kScreenHeight = 720;

  App();

  // Runs one frame: input, simulation and drawing.
  void frame();

  bool wantsToQuit() const { return wantsToQuit_; }

 private:
  enum class Screen { MainMenu, MapEditor, Solo, Comp };

  // Starting games
  void startFreeplay();
  void startParkour(int level);
  void startComp();
  void restartSolo();
  void beginCountdown();
  bool isCountingDown(float dt);

  // One function per screen: handle input, update, draw.
  void runMainMenu();
  void runMapEditor();
  void runSolo(float dt);
  void runComp(float dt);

  void updateSolo(float dt);
  void drawSolo();
  void drawBetMenu();
  void drawStory(Rectangle panel) const;
  void updateComp(float dt);
  void drawComp();

  Screen screen_ = Screen::MainMenu;
  bool wantsToQuit_ = false;
  bool paused_ = false;
  float startCountdown_ = 0.0f;  // "Get ready" time left before the snake moves.

  GameMap customMap_;  // The map Freeplay is played on; edited in the map maker.
  MapEditor editor_;

  std::unique_ptr<Game> game_;        // Freeplay or Parkour game in progress.
  bool soloIsParkour_ = false;
  int parkourLevel_ = 0;

  std::unique_ptr<CompMatch> match_;  // Comp match in progress.
};
