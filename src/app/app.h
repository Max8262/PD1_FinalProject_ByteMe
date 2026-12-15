// app.h
// The application: owns the current screen (main menu, "How to play" page,
// map maker, or a game with its roulette and slot machine screens) and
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
  // known at compile time, so main.cpp can use it as App::screenWidth.
  static constexpr int screenWidth = 1280;
  static constexpr int screenHeight = 720;

  // Sets up the default Freeplay map and starts on the main menu.
  App();

  // Runs one frame: input, simulation and drawing.
  void frame();

  // True once the player has clicked Quit; main.cpp then ends its loop.
  bool wantsToQuit() const { return wantsToQuit_; }

  // Developer testing: skips the menu and starts a Freeplay game played by
  // the bot (`all_in_anaconda --bot`). Players never see this.
  void watchBot();

  // Frees the loaded sounds. Called once, just before the program ends.
  void unloadSounds();

 private:
  // Which screen is showing. An `enum class` is a type whose only possible
  // values are the names listed, written as Screen::MainMenu and so on.
  // "Solo" is a Freeplay game in progress.
  enum class Screen { MainMenu, Intro, MapEditor, Solo };

  // Starting games
  void startFreeplay();
  void beginCountdown();
  bool isCountingDown(float dt);

  // One function per screen: handle input, update, draw.
  void runMainMenu();
  void runMapEditor();
  void runIntro();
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
  float wheelRotation() const;
  void updateShow(float dt);
  void noticePickups();
  bool noticeCrash();
  void updateMusic(float dt);
  void drawRoundScreen();
  void drawSlotScreen();
  void drawStatsScreen();

  Screen screen_ = Screen::MainMenu;
  bool wantsToQuit_ = false;
  bool paused_ = false;
  float startCountdown_ = 0.0f;  // "Get ready" time left before the snake moves.

  GameMap customMap_;  // The map Freeplay is played on; edited in the map maker.
  MapEditor editor_;

  // The Freeplay game in progress. A Game cannot be reset, so
  // whenever a new game starts, game_ is replaced by a fresh Game.
  // It is declared after customMap_ because members are created in the order
  // they are declared, and the first Game is built from customMap_.
  Game game_;

  // After the player gambles, the result is known at once but shown slowly:
  // the wheel turns or the reels spin first. `showing_` says which of the
  // two is on screen, and `showTimer_` how long it has been showing.
  enum class Show { None, Wheel, Slot };
  Show showing_ = Show::None;
  float showTimer_ = 0.0f;
  RoundResult roundResult_;  // What the last round-end choice led to.
  SlotResult slotResult_;    // What the last slot machine spin showed.

  // Sounds, loaded when the App is created.
  Sound betWonSound_;       // Played when a roulette bet wins.
  Sound betLostSound_;      // Played when a roulette bet loses.
  Sound keepSound_;         // Played when keeping the round's pot safely.
  Sound crashSound_;        // Played when the snake crashes and the screen goes black.
  Sound tickSound_;         // One click, played for every pocket the spinning wheel passes.
  Sound celebrationSound_;  // Played once when the Debt is cleared.
  Sound itemSounds_[itemTypeCount] = {};  // Played when each ItemType is collected.
  Sound shieldSavedSound_;                // Played when Tarnished Chip absorbs a crash.
  Sound slotStopSound_;                   // Played as each slot machine reel stops.
  Sound slotSmallWinSound_;               // Played on a non-matching slot spin.
  Sound slotPairSound_;                   // Played when two slot reels match.
  Sound slotJackpotSound_;                // Played when all three slot reels match.
  Sound uiClickSound_;                    // Played on menu and choice clicks.
  Sound pauseOpenSound_;                  // Played when pausing the game.
  Sound pauseCloseSound_;                 // Played when unpausing the game.
  Sound startGongSound_;                  // Played when the start countdown finishes.
  int lastTickPocket_ = 0;        // How many pockets had passed at the last click.
  int lastSlotStoppedReels_ = 0;  // How many slot reels had stopped on the previous frame.
  Music music_;        // The background music of a game.
  float musicVolume_ = 0.0f;  // 0 = silent, 1 = full volume; changed slowly to fade.
  Music bettingMusic_;          // The music of the roulette screen.
  float bettingVolume_ = 0.0f;  // Its loudness, faded the same way.
  Music menuMusic_;             // The music of the main menu and the intro page.
  float menuVolume_ = 0.0f;     // Its loudness, faded the same way.
  Music slotMusic_;             // The music of the slot machine screen.
  float slotVolume_ = 0.0f;     // Its loudness, faded the same way.

  // After a crash the screen goes black for a moment.
  float blackoutTimer_ = 0.0f;  // Seconds of black screen left.
  int seenCrashes_ = 0;         // The game's crash count when it was last checked.
  int seenProtectionSaves_ = 0; // Crashes absorbed by Tarnished Chip when last checked.
  int seenItems_[itemTypeCount] = {};  // Items collected by type when last checked.
  bool celebrated_ = false;     // True once the celebration sound has played this game.

  // Developer testing: the bot presses the keys instead of the player.
  // Only reachable when the game was started with --bot.
  bool developerMode_ = false;
  AutoPlayer bot_;
  bool botPlaying_ = false;
  int botSpeed_ = 1;  // Game frames simulated per drawn frame.
  float botThinkTimer_ = 0.0f;  // How long the bot has been looking at a choice.
};
