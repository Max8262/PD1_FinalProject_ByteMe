// app.cpp
// The code behind App: the main menu, the "How to play" page, the map maker
// and the game screen, including the roulette wheel shown at the end of a
// round and the slot machine of a Jackpot Apple. Each frame, App::frame picks
// the function for the current screen; that function reads the keys, updates
// and draws.
#include "app/app.h"

#include <algorithm>
#include <string>
#include <vector>

#include "core/game_config.h"
#include "core/game_modes.h"
#include "raylib.h"
#include "ui/board_view.h"
#include "ui/casino_view.h"
#include "ui/hud.h"
#include "ui/intro_page.h"
#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file. It is used
// for constants and helper functions that no other file needs.
namespace {

// screen settings
// <AI assisted>
const Rectangle soloBoardArea = {300, 20, 680, 680};   // The board, in the middle.
const Rectangle soloLeftPanel = {20, 20, 260, 680};    // Money, left of the board.
const Rectangle soloRightPanel = {1000, 20, 260, 680}; // The snake, right of the board.

const int defaultMapSize = 20;      // The Freeplay map starts as a 20 x 20 square.
const float maxFrameTime = 0.1f;    // Longest time one frame may count for, in seconds.
const float startCountdown = 1.5f;  // Seconds of "Get ready" before a game moves.

// --- Watching the bot ---
const int botSpeedStep = 4;       // Tab cycles x1 -> x4 -> x16 -> x1.
const int maxBotSpeed = 16;      // The fastest the bot can be watched at.

// --- Gambling screens (seconds) ---
const float wheelSpinTime = 6.0f;  // How long the roulette wheel turns.
const float slotSpinTime = 1.6f;   // Until the last slot reel stops.
const float resultTime = 1.6f;     // How long a result stays on screen.
const float blackoutTime = 2.5f;   // How long the screen stays black after a crash.
const float musicFadeTime = 1.3f;   // How long the music takes to fade in or out.
const float slotMusicLoudness = 1.4f;  // The slot machine music is quiet, so it plays 40% louder.
const float musicFastSpeed = 1.1f;  // Music speed during a Hot Streak (1 = normal).
const float musicSlowSpeed = 0.9f;  // Music speed during Cold Feet.
const float botThinkTime = 1.5f;   // How long the bot leaves a choice on screen before picking.

// movement input
std::vector<Direction> pressedDirections() {
  std::vector<Direction> pressed;
  if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) pressed.push_back(Direction::Up);
  if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) pressed.push_back(Direction::Down);
  if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) pressed.push_back(Direction::Left);
  if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) pressed.push_back(Direction::Right);
  return pressed;
}

// Darkens an area and writes a headline with one line of help under it.
// Used for the "paused", "get ready", win and game over messages.
// <AI assisted>
void drawOverlay(Rectangle area, const char* headline, Color headlineColor, const char* help) {
  // Fade makes a colour see-through: black at 65% lets the board show a little.
  DrawRectangleRec(area, Fade(BLACK, 0.65f));

  // Find the middle of the area. Rectangles use float, but text positions are
  // whole pixels, so static_cast<int> converts (it drops the fraction).
  const int centerX = static_cast<int>(area.x + area.width / 2);
  const int centerY = static_cast<int>(area.y + area.height / 2);
  drawTextCentered(headline, centerX, centerY - 50, 48, headlineColor);
  drawTextCentered(help, centerX, centerY + 14, theme::textSize, theme::textColor);
}

}  // namespace

// Builds the default map, then the map maker and the first Game from it.
// Game has no "empty" state, so game_ has to be given a Freeplay game here,
// even though nothing is played until the player starts a game from the menu.
App::App()
    : customMap_(GameMap::fromShape(MapShape::Rectangle, defaultMapSize, defaultMapSize)),
      editor_(customMap_),
      game_(makeFreeplaySetup(customMap_)) {
  // Load the sound files once, at the start. The path is relative to the
  // folder the game is started from.
  betWonSound_ = LoadSound("music/interface-sounds/Audio/confirmation_001.ogg");
  betLostSound_ = LoadSound("music/sfx/roulette_lose.wav");
  keepSound_ = LoadSound("music/sfx/roulette_keep.wav");
  crashSound_ = LoadSound("music/interface-sounds/Audio/error_004.ogg");
  tickSound_ = LoadSound("music/wheel_tick.ogg");
  celebrationSound_ = LoadSound("music/celebration/win_sound.mp3");

  itemSounds_[static_cast<int>(ItemType::Coin)] =
      LoadSound("music/casino-audio/Audio/chips-collide-1.ogg");
  itemSounds_[static_cast<int>(ItemType::Apple)] = LoadSound("music/sfx/apple_eat.wav");
  itemSounds_[static_cast<int>(ItemType::JackpotApple)] = LoadSound("music/sfx/jackpot_apple.wav");
  itemSounds_[static_cast<int>(ItemType::SpeedUp)] = LoadSound("music/sfx/speed_up.wav");
  itemSounds_[static_cast<int>(ItemType::SpeedDown)] = LoadSound("music/sfx/speed_down.wav");
  itemSounds_[static_cast<int>(ItemType::ReverseControl)] =
      LoadSound("music/sfx/reverse_control.wav");
  itemSounds_[static_cast<int>(ItemType::HeadInversion)] = LoadSound("music/sfx/head_swap.wav");
  itemSounds_[static_cast<int>(ItemType::Protection)] = LoadSound("music/sfx/shield_pickup.wav");
  itemSounds_[static_cast<int>(ItemType::Portal)] = LoadSound("music/sfx/portal_warp.wav");
  itemSounds_[static_cast<int>(ItemType::Magnet)] = LoadSound("music/sfx/magnet_activate.wav");

  shieldSavedSound_ = LoadSound("music/sfx/shield_saved.wav");
  slotStopSound_ = LoadSound("music/sfx/slot_reel_stop.wav");
  slotSmallWinSound_ = LoadSound("music/sfx/slot_small_win.wav");
  slotPairSound_ = LoadSound("music/sfx/slot_pair.wav");
  slotJackpotSound_ = LoadSound("music/sfx/slot_jackpot.wav");
  uiClickSound_ = LoadSound("music/sfx/ui_click.wav");
  pauseOpenSound_ = LoadSound("music/sfx/pause_open.wav");
  pauseCloseSound_ = LoadSound("music/sfx/pause_close.wav");
  startGongSound_ = LoadSound("music/sfx/start_gong.wav");

  // The background music is a long file, so it is a Music stream: raylib
  // reads it from the disk bit by bit while it plays. It is started here and
  // paused straight away; updateMusic decides when it is heard.
  music_ = LoadMusicStream("music/background-music/media_1hour.ogg");
  PlayMusicStream(music_);
  PauseMusicStream(music_);

  // The betting music, heard on the roulette screen, works the same way.
  bettingMusic_ = LoadMusicStream("music/background-music/funky_menu_loop.mp3");
  PlayMusicStream(bettingMusic_);
  PauseMusicStream(bettingMusic_);

  // The menu music, heard on the main menu and the intro page.
  menuMusic_ = LoadMusicStream("music/background-music/downtempo_loop.wav");
  PlayMusicStream(menuMusic_);
  PauseMusicStream(menuMusic_);

  // The slot machine music, heard on the slot machine screen.
  slotMusic_ = LoadMusicStream("music/background-music/slot_head_in_the_sand.ogg");
  PlayMusicStream(slotMusic_);
  PauseMusicStream(slotMusic_);
}

// Frees the sounds. main.cpp calls this before it closes the audio device.
void App::unloadSounds() {
  UnloadSound(betWonSound_);
  UnloadSound(betLostSound_);
  UnloadSound(keepSound_);
  UnloadSound(crashSound_);
  UnloadSound(tickSound_);
  UnloadSound(celebrationSound_);
  for (int i = 0; i < itemTypeCount; i++) UnloadSound(itemSounds_[i]);
  UnloadSound(shieldSavedSound_);
  UnloadSound(slotStopSound_);
  UnloadSound(slotSmallWinSound_);
  UnloadSound(slotPairSound_);
  UnloadSound(slotJackpotSound_);
  UnloadSound(uiClickSound_);
  UnloadSound(pauseOpenSound_);
  UnloadSound(pauseCloseSound_);
  UnloadSound(startGongSound_);
  UnloadMusicStream(music_);
  UnloadMusicStream(bettingMusic_);
  UnloadMusicStream(menuMusic_);
  UnloadMusicStream(slotMusic_);
}

// Fades one piece of music in or out. `volume` is that music's loudness from
// 0 (silent) to 1 (full); it moves a little each frame towards 1 when the
// music should be heard and towards 0 when it should not, which makes the
// fade. A whole fade takes musicFadeTime seconds. `float& volume` is a
// reference, so the caller's variable is the one that changes. `loudness`
// makes one piece louder or quieter than the others (1 = as recorded).
static void fadeMusic(Music music, float& volume, bool shouldPlay, float dt, float loudness) {
  const float step = dt / musicFadeTime;
  if (shouldPlay) {
    volume = std::min(volume + step, 1.0f);
  } else {
    volume = std::max(volume - step, 0.0f);
  }
  SetMusicVolume(music, volume * loudness);

  // Once the music has faded out completely it is paused, so it carries on
  // from the same place when it fades back in.
  if (volume > 0.0f) {
    ResumeMusicStream(music);
  } else {
    PauseMusicStream(music);
  }

  // A Music stream has to be fed every frame, or it runs out of sound.
  UpdateMusicStream(music);
}

// There are four pieces of music. The background music plays during a game.
// It fades out while the roulette wheel or the slot machine is on screen,
// during the black screen after a crash, and for good once the Debt is cleared. The betting music plays only on the
// roulette screen at the end of a day, and the slot machine music only on
// the slot machine screen. The menu music plays on the main menu and the
// intro page.
void App::updateMusic(float dt) {
  const GameStatus status = game_.status();
  const bool inGame = screen_ == Screen::Solo;
  const bool inMenu = screen_ == Screen::MainMenu || screen_ == Screen::Intro;
  const bool atRoulette = showing_ == Show::Wheel || status == GameStatus::AwaitingRoundChoice;
  const bool atSlot = showing_ == Show::Slot || status == GameStatus::AwaitingSlotChoice;
  const bool crashed = blackoutTimer_ > 0.0f;  // The black crash screen is showing.
  const bool won = status == GameStatus::Won;  // The Debt is cleared: the stat screen is showing.

  fadeMusic(music_, musicVolume_, inGame && !atRoulette && !atSlot && !crashed && !won, dt, 1.0f);
  fadeMusic(bettingMusic_, bettingVolume_, inGame && atRoulette, dt, 1.0f);
  fadeMusic(slotMusic_, slotVolume_, inGame && atSlot, dt, slotMusicLoudness);
  fadeMusic(menuMusic_, menuVolume_, inMenu, dt, 1.0f);

  // The background music follows the snake: it plays faster during a Hot
  // Streak and slower during Cold Feet. raylib calls the playing speed
  // "pitch", because faster music also sounds higher.
  float speed = 1.0f;
  if (game_.effects().active(EffectType::SpeedUp)) speed *= musicFastSpeed;
  if (game_.effects().active(EffectType::SpeedDown)) speed *= musicSlowSpeed;
  SetMusicPitch(music_, speed);
}

// Runs one frame of whichever screen is showing. main.cpp calls this about
// 60 times per second.
// <AI assisted>
void App::frame() {
  // GetFrameTime is the time since the last frame, in seconds (dt, "delta
  // time"). A long pause (dragging the window, a slow frame) must not make
  // the snake jump many cells at once, so dt is capped.
  const float dt = std::min(GetFrameTime(), maxFrameTime);

  if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
  updateMusic(dt);

  // Everything is laid out for a 1280 x 720 screen. To fill a bigger window,
  // the whole picture is scaled up (keeping its shape) and centred.
  // The scale is the smaller of "how many times wider" and "how many times
  // taller" the window is, so the picture fits in both directions.
  const float scaleX = static_cast<float>(GetScreenWidth()) / screenWidth;
  const float scaleY = static_cast<float>(GetScreenHeight()) / screenHeight;
  const float scale = std::min(scaleX, scaleY);

  // The space left over is split evenly, which centres the picture.
  const float offsetX = (GetScreenWidth() - screenWidth * scale) / 2.0f;
  const float offsetY = (GetScreenHeight() - screenHeight * scale) / 2.0f;

  // The mouse position is converted back the other way (shift, then shrink),
  // so GetMousePosition gives 1280 x 720 coordinates and buttons still line up.
  SetMouseOffset(static_cast<int>(-offsetX), static_cast<int>(-offsetY));
  SetMouseScale(1.0f / scale, 1.0f / scale);

  // A Camera2D tells raylib to move and zoom everything that is drawn between
  // BeginMode2D and EndMode2D. This is what scales the picture.
  Camera2D camera = {};
  camera.offset = {offsetX, offsetY};
  camera.zoom = scale;

  // All drawing has to happen between BeginDrawing and EndDrawing. EndDrawing
  // shows the finished picture in the window.
  BeginDrawing();
  ClearBackground(theme::backgroundColor);
  BeginMode2D(camera);
  switch (screen_) {
    case Screen::MainMenu:  runMainMenu(); break;
    case Screen::MapEditor: runMapEditor(); break;
    case Screen::Intro:     runIntro(); break;
    case Screen::Solo:      runSolo(dt); break;
  }
  EndMode2D();
  EndDrawing();
}

// ===========================================================================
// Starting games
// ===========================================================================

// Starts a new Freeplay game on the player's map and shows the game screen.
void App::startFreeplay() {
  // Replace the old game with a brand new one.
  game_ = Game(makeFreeplaySetup(customMap_));
  beginCountdown();
  screen_ = Screen::Solo;
}

// Developer testing (--bot): starts a Freeplay game with the bot in control.
void App::watchBot() {
  developerMode_ = true;
  startFreeplay();
  botPlaying_ = true;
  botSpeed_ = 1;
}

// Every new game starts unpaused with a short "Get ready" moment, so the
// player can look at the map before the snake sets off.
void App::beginCountdown() {
  paused_ = false;
  blackoutTimer_ = 0.0f;         // A new game has no crash to show...
  seenCrashes_ = 0;              // ...and its crash count starts at zero.
  seenProtectionSaves_ = 0;      // Neither has a Tarnished Chip saved a crash yet.
  for (int i = 0; i < itemTypeCount; i++) seenItems_[i] = 0;
  celebrated_ = false;           // The celebration sound has not played yet.
  botThinkTimer_ = 0.0f;
  lastSlotStoppedReels_ = 0;
  showing_ = Show::None;  // No wheel or slot machine left over from the last game.
  startCountdown_ = startCountdown;
}

// Ticks the countdown. True while the game should still hold still.
bool App::isCountingDown(float dt) {
  if (startCountdown_ <= 0.0f) return false;
  startCountdown_ -= dt;
  if (startCountdown_ <= 0.0f) PlaySound(startGongSound_);
  return true;
}

// ===========================================================================
// Main menu
// ===========================================================================

// The main menu screen: the title and the three buttons.
// <AI assisted>
void App::runMainMenu() {
  // Title and slogan, centred across the screen.
  const int centerX = screenWidth / 2;
  drawTextCentered("ALL-IN ANACONDA", centerX, 90, theme::titleSize, theme::accentColor);
  drawTextCentered("Go ALL IN", centerX, 170, theme::textSize,
                   theme::textDimColor);

  // AI-assisted
  const Rectangle freeplayButton = {480, 300, 320, 52};
  const Rectangle mapMakerButton = {480, 368, 320, 52};
  const Rectangle quitButton = {480, 436, 320, 52};

  botPlaying_ = false;  // A game started from the menu is played by the player.

  // The buttons are "immediate mode": drawButton draws the button and also
  // returns true if it was clicked this frame, so each `if` is the click handler.
  if (drawButton(freeplayButton, "Freeplay")) {
    PlaySound(uiClickSound_);
    screen_ = Screen::Intro;  // "How to play" first.
  }
  if (drawButton(mapMakerButton, "Map Maker")) {
    PlaySound(uiClickSound_);
    // Open the map maker with a fresh copy of the current map to draw on.
    editor_ = MapEditor(customMap_);
    screen_ = Screen::MapEditor;
  }
  if (drawButton(quitButton, "Quit")) wantsToQuit_ = true;

  // TextFormat works like printf: each %d is replaced by the next number. The
  // text it returns only stays valid for a short time, so it is used at once.
  const char* mapLine = TextFormat("Current map: %d x %d  (change it in the Map Maker)",
                                   customMap_.width(), customMap_.height());
  drawTextCentered(mapLine, centerX, 524, theme::smallSize, theme::textDimColor);
}

// ===========================================================================
// Intro page
// ===========================================================================

// The "How to play" page shown before a game. The page itself is drawn by
// intro_page.cpp; this only reacts to Start and Back.
void App::runIntro() {
  const IntroAction action = updateAndDrawIntroPage();
  if (action != IntroAction::None) PlaySound(uiClickSound_);
  if (action == IntroAction::Start) startFreeplay();
  if (action == IntroAction::Back) screen_ = Screen::MainMenu;
}

// ===========================================================================
// Map maker
// ===========================================================================

// The map maker screen. The editor does the work; this only reacts when the
// player leaves it with "Play Freeplay" or "Back to menu".
void App::runMapEditor() {
  const MapEditor::Action action = editor_.updateAndDraw();
  if (action == MapEditor::Action::None) return;

  PlaySound(uiClickSound_);

  // Keep the drawing only if it can actually be played on.
  if (MapEditor::isPlayable(editor_.map())) customMap_ = editor_.map();

  if (action == MapEditor::Action::Play) {
    screen_ = Screen::Intro;  // "How to play" first, then the game.
  } else {
    screen_ = Screen::MainMenu;
  }
}

// ===========================================================================
// The game screen (Freeplay)
// ===========================================================================

// The game screen: first update the game, then draw it.
void App::runSolo(float dt) {
  updateSolo(dt);
  if (screen_ == Screen::Solo) drawSolo();  // The update may have left the screen.
}

// Reads the keyboard and moves the game forward by `dt` seconds. The checks
// are in order of priority, and most of them end the function early.
void App::updateSolo(float dt) {
  // Esc and R work at any time, even when paused or after the game ended.
  if (IsKeyPressed(KEY_ESCAPE)) {
    screen_ = Screen::MainMenu;
    return;
  }
  if (IsKeyPressed(KEY_R)) {
    startFreeplay();  // R starts the game again on the same map.
    return;
  }
  updateBotKeys();

  // A wheel or slot machine result is being shown: only its clock runs.
  // This comes before the "won" check, because the bet that clears the Debt
  // still has to show its result before the win screen appears.
  if (showing_ != Show::None) {
    updateShow(dt);
    return;
  }

  // The screen is black after a crash: wait for it to pass.
  if (blackoutTimer_ > 0.0f) {
    blackoutTimer_ -= dt;
    return;
  }

  // A finished game no longer updates. The first time this is reached the
  // stat screen has just appeared, so the celebration sound plays once.
  const GameStatus status = game_.status();
  if (status == GameStatus::Won) {
    if (!celebrated_) PlaySound(celebrationSound_);
    celebrated_ = true;
    return;
  }

  // P switches the pause on and off, but not while a gambling screen is
  // waiting for an answer. Nothing below runs while paused.
  const bool choosing = status == GameStatus::AwaitingRoundChoice ||
                        status == GameStatus::AwaitingSlotChoice;
  if (IsKeyPressed(KEY_P) && !choosing) {
    paused_ = !paused_;
    PlaySound(paused_ ? pauseOpenSound_ : pauseCloseSound_);
  }
  if (paused_ && !choosing) return;

  if (botPlaying_) {
    updateSoloWithBot(dt);
    return;
  }

  // End of a round: 1 keeps the money, 2 / 3 / 4 bet it on a colour. (The
  // cards on the screen can be clicked too; see drawRoundScreen.)
  if (status == GameStatus::AwaitingRoundChoice) {
    if (IsKeyPressed(KEY_ONE)) startRoundShow(RoundChoice::Keep);
    else if (IsKeyPressed(KEY_TWO)) startRoundShow(RoundChoice::Red);
    else if (IsKeyPressed(KEY_THREE)) startRoundShow(RoundChoice::Black);
    else if (IsKeyPressed(KEY_FOUR)) startRoundShow(RoundChoice::Green);
    return;
  }

  // Jackpot Apple: 1 spins for coin value, 2 for the Percentage.
  if (status == GameStatus::AwaitingSlotChoice) {
    if (IsKeyPressed(KEY_ONE)) startSlotShow(SlotTarget::CoinValue);
    else if (IsKeyPressed(KEY_TWO)) startSlotShow(SlotTarget::Percentage);
    return;
  }

  // Normal play: pass the turns to the game, then let it move the snake.
  for (Direction direction : pressedDirections()) game_.steer(direction);
  if (isCountingDown(dt)) return;  // Turns pressed now are remembered.
  game_.update(dt);
  noticePickups();
  noticeCrash();
}

// Plays the pickup sound for any item type collected during the update that just
// ran, as well as the Tarnished Chip save sound when a crash was absorbed.
void App::noticePickups() {
  const GameStats& stats = game_.stats();
  const bool silentBot = botPlaying_ && botSpeed_ > 1;

  for (int i = 0; i < itemTypeCount; i++) {
    if (stats.itemsCollected[i] != seenItems_[i]) {
      seenItems_[i] = stats.itemsCollected[i];
      if (!silentBot) PlaySound(itemSounds_[i]);
    }
  }
  if (stats.protectionRespawns != seenProtectionSaves_) {
    seenProtectionSaves_ = stats.protectionRespawns;
    if (!silentBot) PlaySound(shieldSavedSound_);
  }
}

// Checks whether the snake crashed in the update that just ran. If it did,
// the screen goes black for a moment. Returns true when that happened.
bool App::noticeCrash() {
  if (game_.crashCount() == seenCrashes_) return false;  // No new crash.
  seenCrashes_ = game_.crashCount();

  // When the bot runs faster than normal, nothing is shown slowly.
  if (botPlaying_ && botSpeed_ > 1) return false;
  blackoutTimer_ = blackoutTime;
  PlaySound(crashSound_);  // The crash sound goes with the black screen.
  return true;
}

// Developer testing only (the game must be started with --bot): B hands the
// snake to the bot or takes it back, Tab changes how fast the bot's game runs.
void App::updateBotKeys() {
  if (!developerMode_) return;
  if (IsKeyPressed(KEY_B)) {
    botPlaying_ = !botPlaying_;
    botThinkTimer_ = 0.0f;
  }
  if (botPlaying_ && IsKeyPressed(KEY_TAB)) {
    // Go up one speed step, or back to x1 after the fastest.
    if (botSpeed_ >= maxBotSpeed) {
      botSpeed_ = 1;
    } else {
      botSpeed_ = botSpeed_ * botSpeedStep;
    }
  }
}

// The bot plays instead of the keyboard. At higher speeds the game simply
// advances several frames for every frame that is drawn.
void App::updateSoloWithBot(float dt) {
  if (isCountingDown(dt)) return;

  // One pass of the loop is one game frame.
  for (int i = 0; i < botSpeed_; i++) {
    // The bot answers the gambling screens itself. At normal speed the
    // wheel or the reels are shown, so stop here and let the show run. At
    // higher speeds the result is applied without showing it.
    const bool choosing = game_.status() == GameStatus::AwaitingRoundChoice ||
                          game_.status() == GameStatus::AwaitingSlotChoice;
    if (choosing && botSpeed_ == 1) {
      // Leave the choice on screen for a moment before the bot picks, so
      // whoever is watching can read it.
      botThinkTimer_ += dt;
      if (botThinkTimer_ < botThinkTime) return;
      botThinkTimer_ = 0.0f;
    }

    if (game_.status() == GameStatus::AwaitingRoundChoice) {
      if (botSpeed_ == 1) {
        startRoundShow(bot_.chooseRound());
        return;
      }
      game_.chooseRound(bot_.chooseRound());
    } else if (game_.status() == GameStatus::AwaitingSlotChoice) {
      if (botSpeed_ == 1) {
        startSlotShow(bot_.chooseSlotTarget());
        return;
      }
      game_.spinSlot(bot_.chooseSlotTarget());
    } else {
      bot_.playMoves(game_);
    }
    game_.update(dt);
    noticePickups();
    if (noticeCrash()) return;  // The screen goes black: stop for now.

    // Stop early when the game has ended.
    if (game_.status() == GameStatus::Won) break;
  }
}

// A strip along the bottom of `area` saying that the bot is in control.
// <AI assisted>
void App::drawBotBanner(Rectangle area) const {
  if (!botPlaying_) return;

  // The strip is 32 pixels high and as wide as the area.
  const Rectangle strip = {area.x, area.y + area.height - 32, area.width, 32};
  DrawRectangleRec(strip, Fade(BLACK, 0.75f));

  const char* text = TextFormat("BOT PLAYING  x%d      B: take over      Tab: speed", botSpeed_);
  const int centerX = static_cast<int>(area.x + area.width / 2);
  const int textY = static_cast<int>(strip.y) + 8;
  drawTextCentered(text, centerX, textY, theme::smallSize, theme::accentColor);
}

// ===========================================================================
// The gambling screens (Freeplay)
// ===========================================================================

// The player chose what to do with the round's money. The game works out
// the result at once; the screen then takes a few seconds to show it.
void App::startRoundShow(RoundChoice choice) {
  roundResult_ = game_.chooseRound(choice);
  showing_ = Show::Wheel;
  showTimer_ = 0.0f;
  lastTickPocket_ = 0;  // The wheel starts at pocket 0.
  PlaySound(choice == RoundChoice::Keep ? keepSound_ : uiClickSound_);
}

// The player chose what the slot machine should raise.
void App::startSlotShow(SlotTarget target) {
  slotResult_ = game_.spinSlot(target);
  showing_ = Show::Slot;
  showTimer_ = 0.0f;
  lastSlotStoppedReels_ = 0;
  PlaySound(uiClickSound_);
}

// How long the current show lasts, in seconds.
float App::showLength() const {
  if (showing_ == Show::Slot) return slotSpinTime + resultTime;
  // Keeping the money spins nothing, so only the result is shown.
  if (roundResult_.choice == RoundChoice::Keep) return resultTime;
  return wheelSpinTime + resultTime;
}

// Runs the clock of the show. Space or Enter skips ahead: during the spin it
// jumps to the result, and during the result it closes the show.
// How far the roulette wheel has turned, in degrees, at this moment of the
// show. It turns four times and then on to the winning pocket. It starts
// fast and slows down: `progress` runs from 0 to 1 over the spin, and the
// "ease out" formula covers most of the distance early.
float App::wheelRotation() const {
  float progress = showTimer_ / wheelSpinTime;
  if (progress > 1.0f) progress = 1.0f;  // The spin is over: stay on the winning pocket.
  const float remaining = 1.0f - progress;
  const float eased = 1.0f - remaining * remaining * remaining;
  const float finalRotation = 4 * 360.0f + wheelRotationFor(roundResult_.pocket);
  return finalRotation * eased;
}

void App::updateShow(float dt) {
  const float timeBefore = showTimer_;  // Remembered to notice the moment the wheel stops.
  showTimer_ += dt;

  const bool skip = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);
  if (skip) {
    const float resultStart = showLength() - resultTime;  // When the spin ends.
    if (showTimer_ < resultStart) {
      showTimer_ = resultStart;  // Skip the spin, still show the result.
    } else {
      showing_ = Show::None;
    }
  }

  // While the wheel turns it clicks once for every pocket that passes the
  // ball, so the clicks come quickly at first and slow down with the wheel.
  // Dividing the angle turned so far by the size of one pocket gives the
  // number of pockets passed; when that number changes, a new pocket arrived.
  const bool spinning = showing_ == Show::Wheel && roundResult_.choice != RoundChoice::Keep &&
                        showTimer_ < wheelSpinTime;
  if (spinning) {
    const float pocketDegrees = 360.0f / wheelPockets;
    const int pocketsPassed = static_cast<int>(wheelRotation() / pocketDegrees);
    if (pocketsPassed != lastTickPocket_) {
      PlaySound(tickSound_);
      lastTickPocket_ = pocketsPassed;
    }
  }

  // The wheel stopped during this frame (the clock went past the end of the
  // spin): play either the winning or losing outcome sound once.
  const bool isBet = showing_ == Show::Wheel && roundResult_.choice != RoundChoice::Keep;
  const bool justStopped = timeBefore < wheelSpinTime && showTimer_ >= wheelSpinTime;
  if (isBet && justStopped) {
    PlaySound(roundResult_.won ? betWonSound_ : betLostSound_);
  }

  // On the slot machine screen, play a latch sound each time a reel stops,
  // followed by the outcome sound once all three reels have settled.
  if (showing_ == Show::Slot) {
    int stoppedReels = 0;
    for (int reel = 0; reel < slotReels; reel++) {
      const float stopTime = slotSpinTime * (reel + 1) / slotReels;
      if (showTimer_ >= stopTime) stoppedReels++;
    }
    if (stoppedReels > lastSlotStoppedReels_) {
      PlaySound(slotStopSound_);
      lastSlotStoppedReels_ = stoppedReels;
    }
    const bool slotJustStopped = timeBefore < slotSpinTime && showTimer_ >= slotSpinTime;
    if (slotJustStopped) {
      if (slotResult_.outcome == SlotOutcome::Triple) {
        PlaySound(slotJackpotSound_);
      } else if (slotResult_.outcome == SlotOutcome::Pair) {
        PlaySound(slotPairSound_);
      } else {
        PlaySound(slotSmallWinSound_);
      }
    }
  }

  if (showTimer_ >= showLength()) showing_ = Show::None;
}

// The round-end screen: this round's money, the wheel, and Keep / Red /
// Black / Green. After a choice it shows the wheel spinning and the result.
// <AI assisted>
void App::drawRoundScreen() {
  // This screen covers the whole picture.
  DrawRectangle(0, 0, screenWidth, screenHeight, theme::backgroundColor);
  const int centerX = screenWidth / 2;
  const Vector2 wheelCenter = {640.0f, 300.0f};
  const float wheelRadius = 170.0f;
  const bool choosing = showing_ != Show::Wheel;  // Still waiting for the player.

  // While choosing, the money and round number shown are the game's current
  // round. Afterwards the game has already moved on to the next round, so
  // use the saved result and the round before the current one.
  int money = roundResult_.roundMoney;
  int roundNumber = game_.roundNumber() - 1;
  if (choosing) {
    money = game_.roundMoney();
    roundNumber = game_.roundNumber();
  }
  drawTextCentered(TextFormat("Day %d", roundNumber), centerX, 30, theme::textSize,
                   theme::textDimColor);
  drawTextCentered(formatNumber(money).c_str(), centerX, 58, 48, theme::accentColor);

  if (choosing) {
    drawRouletteWheel(wheelCenter, wheelRadius, 0.0f);

    // Four cards in a row. Each shows what the player would walk away with.
    const RoundChoice choices[roundChoiceCount] = {RoundChoice::Keep, RoundChoice::Red,
                                                    RoundChoice::Black, RoundChoice::Green};
    const Color fills[roundChoiceCount] = {theme::buttonColor, pocketPaint(PocketColor::Red),
                                            pocketPaint(PocketColor::Black),
                                            pocketPaint(PocketColor::Green)};
    for (int i = 0; i < roundChoiceCount; i++) {
      const Rectangle card = {150.0f + i * 248.0f, 540.0f, 230.0f, 120.0f};
      const int winAmount = roundWinnings(choices[i], money);
      const std::string title = std::to_string(i + 1) + "  " + roundChoiceName(choices[i]);
      const std::string amount = "Win " + formatNumber(winAmount);
      const bool clicked =
          drawChoiceCard(card, title.c_str(), amount.c_str(), theme::textSize, fills[i]);
      // While the bot is playing, the cards are only for looking at.
      if (clicked && !botPlaying_) startRoundShow(choices[i]);
    }
    return;
  }

  // --- After the choice ---
  const bool kept = roundResult_.choice == RoundChoice::Keep;
  const bool spinning = !kept && showTimer_ < wheelSpinTime;

  // A kept pot leaves the wheel still. A bet shows it wherever the spin has
  // got to (once the spin is over, that is the winning pocket).
  if (kept) {
    drawRouletteWheel(wheelCenter, wheelRadius, 0.0f);
  } else {
    drawRouletteWheel(wheelCenter, wheelRadius, wheelRotation());
  }

  if (spinning) {
    const std::string onWhat = std::string("On ") + roundChoiceName(roundResult_.choice);
    drawTextCentered(onWhat.c_str(), centerX, 570, theme::headingSize, theme::textDimColor);
    return;
  }

  // The result: what happened, and what it did to the player's money.
  std::string headline = "KEPT";
  if (!kept) {
    const PocketColor landed = pocketColor(roundResult_.pocket);
    headline = "BLACK";
    if (landed == PocketColor::Red) headline = "RED";
    if (landed == PocketColor::Green) headline = "GREEN";
  }
  std::string moneyLine = "Banked " + formatNumber(roundResult_.banked);
  Color color = theme::goodColor;
  if (!roundResult_.won) {
    moneyLine = "Lost " + formatNumber(roundResult_.roundMoney);
    color = theme::badColor;
  }
  drawTextCentered(headline.c_str(), centerX, 540, 60, color);
  drawTextCentered(moneyLine.c_str(), centerX, 612, theme::headingSize, theme::textDimColor);
}

// The Jackpot Apple screen: pick Coin value or Percentage (the chance that
// Snake Dollars appear), then watch the three reels stop one by one.
// <AI assisted>
void App::drawSlotScreen() {
  DrawRectangle(0, 0, screenWidth, screenHeight, theme::backgroundColor);
  const int centerX = screenWidth / 2;
  drawTextCentered("JACKPOT APPLE", centerX, 70, 40, theme::accentColor);

  // Step 1: two big cards showing the current value of each choice.
  if (showing_ != Show::Slot) {
    const Rectangle valueCard = {210.0f, 170.0f, 416.0f, 260.0f};
    const Rectangle percentCard = {654.0f, 170.0f, 416.0f, 260.0f};
    const char* valueNow = TextFormat("x%.2f", game_.coinBoost());
    const bool valueClicked =
        drawChoiceCard(valueCard, "1  Coin value", valueNow, 84, theme::panelColor);
    const char* percentNow = TextFormat("%d%%", game_.percentage());
    const bool percentClicked =
        drawChoiceCard(percentCard, "2  Percentage", percentNow, 84, theme::panelColor);

    // While the bot is playing, the cards are only for looking at.
    if (!botPlaying_) {
      if (valueClicked) startSlotShow(SlotTarget::CoinValue);
      else if (percentClicked) startSlotShow(SlotTarget::Percentage);
    }
    drawTextCentered("Pick one to spin for", centerX, 470, theme::headingSize, theme::textDimColor);
    return;
  }

  // Step 2: the reels. Reel 0 stops first, then reel 1, then reel 2.
  const bool allStopped = showTimer_ >= slotSpinTime;
  for (int reel = 0; reel < slotReels; reel++) {
    const Rectangle box = {330.0f + reel * 210.0f, 170.0f, 200.0f, 230.0f};
    const float stopTime = slotSpinTime * (reel + 1) / slotReels;
    const bool stopped = showTimer_ >= stopTime;

    // A reel that is still spinning flips through the symbols quickly.
    int symbol = slotResult_.reels[reel];
    if (!stopped) symbol = (static_cast<int>(showTimer_ * 14.0f) + reel) % slotSymbols;
    drawSlotReel(box, symbol, stopped, allStopped);
  }
  if (!allStopped) return;

  // Step 3: the result. Every spin wins something; matching reels win more.
  const char* headline = "SMALL WIN";
  if (slotResult_.outcome == SlotOutcome::Pair) headline = "PAIR";
  if (slotResult_.outcome == SlotOutcome::Triple) headline = "JACKPOT";

  std::string line;
  if (slotResult_.target == SlotTarget::CoinValue) {
    line = TextFormat("Coins now pay x%.2f", game_.coinBoost());
  } else {
    line = TextFormat("Coin chance is now %d%%", game_.percentage());
  }
  drawTextCentered(headline, centerX, 450, 60, theme::goodColor);
  drawTextCentered(line.c_str(), centerX, 524, theme::headingSize, theme::textDimColor);
}

// Draws the game screen: board, side panel, and any message on top.
// <AI assisted>
void App::drawSolo() {
  // Right after a crash the whole screen is black, with what the crash cost.
  if (blackoutTimer_ > 0.0f) {
    DrawRectangle(0, 0, screenWidth, screenHeight, BLACK);
    const std::string lossLine = "Lost " + formatNumber(game_.lastCrashLoss()) + " Snake Dollars";
    drawTextCentered("YOU CRASHED", screenWidth / 2, 290, 84, theme::badColor);
    drawTextCentered(lossLine.c_str(), screenWidth / 2, 400, theme::headingSize, theme::textColor);
    const char* lengthLine = TextFormat("Back to length %d and apple 0 of %d", config::startLength,
                                        config::applesPerRound);
    drawTextCentered(lengthLine, screenWidth / 2, 450, theme::textSize, theme::textDimColor);
    return;
  }

  // The gambling screens take over the whole picture while they are open
  // or while their result is being shown.
  if (showing_ == Show::Wheel || game_.status() == GameStatus::AwaitingRoundChoice) {
    drawRoundScreen();
    return;
  }
  if (showing_ == Show::Slot || game_.status() == GameStatus::AwaitingSlotChoice) {
    drawSlotScreen();
    return;
  }

  // The game is won: the stat screen replaces the board.
  if (game_.status() == GameStatus::Won) {
    drawStatsScreen();
    return;
  }

  drawBoard(game_, soloBoardArea);

  drawGameHud(game_, soloLeftPanel, soloRightPanel);
  drawBotBanner(soloBoardArea);

  // At most one message is drawn over the board: "paused" or "get ready".
  if (paused_) {
    drawOverlay(soloBoardArea, "PAUSED", theme::textColor, "P: continue");
  } else if (startCountdown_ > 0.0f) {
    drawOverlay(soloBoardArea, "DAY 1", theme::accentColor, "Get ready: pick your first turn");
  }
}

// <AI assisted>
// The stat screen shown when the Debt is cleared: a heading and a list of
// numbers about the run that just ended, one row each.
void App::drawStatsScreen() {
  const GameStats& stats = game_.stats();
  const int centerX = screenWidth / 2;

  drawTextCentered("DEBT CLEARED!", centerX, 40, theme::titleSize, theme::goodColor);
  drawTextCentered("Salazar is back in the game.", centerX, 116, theme::textSize,
                   theme::textDimColor);

  // The time played, split into minutes and seconds. Dividing two ints drops
  // the fraction, and % gives the remainder.
  const int seconds = static_cast<int>(game_.elapsedSeconds());
  const int minutes = seconds / 60;
  const int secondsLeft = seconds % 60;

  // The stats are stored per item type, per crash cause and so on (see
  // game_stats.h). Pick out or add up the ones shown here.
  const int coins = stats.itemsCollected[static_cast<int>(ItemType::Coin)];
  const int apples = stats.itemsCollected[static_cast<int>(ItemType::Apple)];
  int crashes = 0;
  for (int i = 0; i < crashCauseCount; i++) crashes += stats.crashes[i];
  int slotSpins = 0;
  for (int i = 0; i < slotOutcomeCount; i++) slotSpins += stats.slotSpins[i];

  // Bets are the choices Red, Black and Green. Keep (number 0) is counted on
  // its own, so the loop starts at 1.
  const int timesKept = stats.roundsWon[static_cast<int>(RoundChoice::Keep)];
  int betsWon = 0;
  int betsLost = 0;
  for (int i = 1; i < roundChoiceCount; i++) {
    betsWon += stats.roundsWon[i];
    betsLost += stats.roundsLost[i];
  }

  // One row is a label and its value. The round number went up once more
  // after the last day, so the days played are one less.
  struct StatRow {
    const char* label;
    std::string value;
  };
  const StatRow rows[] = {
      {"Time played", TextFormat("%d:%02d", minutes, secondsLeft)},
      {"Days played", std::to_string(game_.roundNumber() - 1)},
      {"Money banked", formatNumber(game_.score())},
      {"Snake Dollars collected", formatNumber(coins)},
      {"Apples eaten", formatNumber(apples)},
      {"Crashes", std::to_string(crashes)},
      {"Times the pot was kept", std::to_string(timesKept)},
      {"Roulette bets won / lost", std::to_string(betsWon) + " / " + std::to_string(betsLost)},
      {"Slot machine spins", std::to_string(slotSpins)},
      {"Final coin boost", TextFormat("x%.2f", game_.coinBoost())},
  };

  // The rows sit in a panel in the middle: labels on the left edge, values
  // lined up on the right edge.
  const Rectangle panel = {340, 160, 600, 450};
  const int rowHeight = 40;
  drawPanel(panel);
  int y = static_cast<int>(panel.y) + 28;
  for (const StatRow& row : rows) {
    const int labelX = static_cast<int>(panel.x) + 32;
    const int valueRight = static_cast<int>(panel.x + panel.width) - 32;
    // MeasureText gives the width of a text, so the value can end at the
    // right edge.
    const int valueWidth = MeasureText(row.value.c_str(), theme::textSize);
    DrawText(row.label, labelX, y, theme::textSize, theme::textDimColor);
    DrawText(row.value.c_str(), valueRight - valueWidth, y, theme::textSize, theme::textColor);
    y += rowHeight;
  }

  drawTextCentered("R: play again        Esc: menu", centerX, 650, theme::textSize,
                   theme::accentColor);
}
