// app.h
// The application: owns the current screen (menu, map maker, a game) and
// connects keyboard input to the game logic and the game logic to the UI.
// main.cpp creates one App and calls frame() on it every frame.
//
// `#pragma once` makes the compiler read this header only once, even when
// several files include it.
#pragma once

#include "core/auto_player.h"
#include "core/game.h"
#include "raylib.h"
#include "ui/map_editor.h"

class App {
 public:
  // The size the screens are laid out for. The window can be any size; the
  // picture is scaled to fit it (see App::frame).
  // `static constexpr` means one fixed value shared by the whole class and
  // known at compile time, so main.cpp can use it as App::kScreenWidth.
  static constexpr int kScreenWidth = 1280;
  static constexpr int kScreenHeight = 720;

  // Sets up the default Freeplay map and starts on the main menu.
  App();

  // Runs one frame: input, simulation and drawing.
  void frame();

  // True once the player has clicked Quit; main.cpp then ends its loop.
  bool wantsToQuit() const { return wantsToQuit_; }

  // Developer testing: skips the menu and starts a Freeplay game played by
  // the bot (`all_in_anaconda --bot`). Players never see this.
  void watchBot();

 private:
  // Which screen is showing. An `enum class` is a type whose only possible
  // values are the names listed, written as Screen::MainMenu and so on.
  // "Solo" is a game in progress, either Freeplay or Parkour.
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

  // The pieces of the game screen (see app.cpp for what each one does).
  void updateSolo(float dt);
  void updateSoloWithBot(float dt);
  void updateBotKeys();
  void drawBotBanner(Rectangle area) const;
  void drawSolo();

  // The gambling screens: the roulette wheel at the end of a round and the
  // slot machine of a Jackpot Apple.
  void startRoundShow(RoundChoice choice);
  void startSlotShow(SlotTarget target);
  float showLength() const;
  void updateShow(float dt);
  void drawRoundScreen();
  void drawSlotScreen();
  void drawStory(Rectangle panel) const;

  Screen screen_ = Screen::MainMenu;
  bool wantsToQuit_ = false;
  bool paused_ = false;
  float startCountdown_ = 0.0f;  // "Get ready" time left before the snake moves.

  GameMap customMap_;  // The map Freeplay is played on; edited in the map maker.
  MapEditor editor_;

  // The Freeplay or Parkour game in progress. A Game cannot be reset, so
  // whenever a new game starts, game_ is replaced by a fresh Game.
  // It is declared after customMap_ because members are created in the order
  // they are declared, and the first Game is built from customMap_.
  Game game_;
  bool soloIsParkour_ = false;  // Which mode game_ is: Parkour or Freeplay.

  // After the player gambles, the result is known at once but shown slowly:
  // the wheel turns or the reels spin first. `showing_` says which of the
  // two is on screen, and `showTimer_` how long it has been showing.
  enum class Show { None, Wheel, Slot };
  Show showing_ = Show::None;
  float showTimer_ = 0.0f;
  RoundResult roundResult_;  // What the last round-end choice led to.
  SlotResult slotResult_;    // What the last slot machine spin showed.
  int parkourLevel_ = 0;        // The Parkour course being played, counted from 0.

  // Developer testing: the bot presses the keys instead of the player.
  // Only reachable when the game was started with --bot.
  bool developerMode_ = false;
  AutoPlayer bot_;
  bool botPlaying_ = false;
  int botSpeed_ = 1;  // Game frames simulated per drawn frame.
  float botThinkTimer_ = 0.0f;  // How long the bot has been looking at a choice.
};
