// app.cpp
// The code behind App: the main menu, the map maker screen and the game
// screen (Freeplay or Parkour). Each frame, App::frame picks the function for
// the current screen; that function reads the keys, updates and draws.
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
#include "ui/theme.h"
#include "ui/widgets.h"

// Everything inside `namespace { }` can only be seen by this file. It is used
// for constants and helper functions that no other file needs.
namespace {

// --- Screen layout (pixels) ---
// A raylib Rectangle is {x, y, width, height}; x and y are the top-left corner.
// The board is the square on the left, the side panel (HUD) is on the right.
const Rectangle kSoloBoardArea = {20, 20, 680, 680};
const Rectangle kSoloHudArea = {720, 20, 540, 680};

const int kDefaultMapSize = 20;      // The Freeplay map starts as a 20 x 20 square.
const float kMaxFrameTime = 0.1f;    // Longest time one frame may count for, in seconds.
const float kStartCountdown = 1.5f;  // Seconds of "Get ready" before a game moves.

// --- Watching the bot ---
const int kBotSpeedStep = 4;       // Tab cycles x1 -> x4 -> x16 -> x1.
const int kMaxBotSpeed = 16;

// --- Gambling screens (seconds) ---
const float kWheelSpinTime = 2.6f;  // How long the roulette wheel turns.
const float kSlotSpinTime = 1.6f;   // Until the last slot reel stops.
const float kResultTime = 1.6f;     // How long a result stays on screen.
const float kBotThinkTime = 1.5f;   // How long the bot leaves a choice on screen before picking.

// Returns the direction keys pressed this frame (WASD or arrows), in a fixed
// order. It is a list because two keys can be pressed in the same frame.
// IsKeyPressed is true only on the frame a key goes down, not while it is held.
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
void drawOverlay(Rectangle area, const char* headline, Color headlineColor, const char* help) {
  // Fade makes a colour see-through: black at 65% lets the board show a little.
  DrawRectangleRec(area, Fade(BLACK, 0.65f));

  // Find the middle of the area. Rectangles use float, but text positions are
  // whole pixels, so static_cast<int> converts (it drops the fraction).
  const int centerX = static_cast<int>(area.x + area.width / 2);
  const int centerY = static_cast<int>(area.y + area.height / 2);
  drawTextCentered(headline, centerX, centerY - 50, 48, headlineColor);
  drawTextCentered(help, centerX, centerY + 14, theme::kTextSize, theme::kText);
}

}  // namespace

// Builds the default map, then the map maker and the first Game from it.
// Game has no "empty" state, so game_ has to be given a Freeplay game here,
// even though nothing is played until the player picks a mode in the menu.
App::App()
    : customMap_(GameMap::fromShape(MapShape::Rectangle, kDefaultMapSize, kDefaultMapSize)),
      editor_(customMap_),
      game_(makeFreeplaySetup(customMap_)) {}

// Runs one frame of whichever screen is showing. main.cpp calls this about
// 60 times per second.
void App::frame() {
  // GetFrameTime is the time since the last frame, in seconds (dt, "delta
  // time"). A long pause (dragging the window, a slow frame) must not make
  // the snake jump many cells at once, so dt is capped.
  const float dt = std::min(GetFrameTime(), kMaxFrameTime);

  if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();

  // Everything is laid out for a 1280 x 720 screen. To fill a bigger window,
  // the whole picture is scaled up (keeping its shape) and centred.
  // The scale is the smaller of "how many times wider" and "how many times
  // taller" the window is, so the picture fits in both directions.
  const float scaleX = static_cast<float>(GetScreenWidth()) / kScreenWidth;
  const float scaleY = static_cast<float>(GetScreenHeight()) / kScreenHeight;
  const float scale = std::min(scaleX, scaleY);

  // The space left over is split evenly, which centres the picture.
  const float offsetX = (GetScreenWidth() - kScreenWidth * scale) / 2.0f;
  const float offsetY = (GetScreenHeight() - kScreenHeight * scale) / 2.0f;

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
  ClearBackground(theme::kBackground);
  BeginMode2D(camera);
  switch (screen_) {
    case Screen::MainMenu:  runMainMenu(); break;
    case Screen::MapEditor: runMapEditor(); break;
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
  soloIsParkour_ = false;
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

// Starts a new Parkour game on the given course and shows the game screen.
void App::startParkour(int level) {
  // `%` is the remainder, so after the last course the number wraps to 0.
  parkourLevel_ = level % parkourLevelCount();
  game_ = Game(makeParkourSetup(parkourLevel_));
  soloIsParkour_ = true;
  beginCountdown();
  screen_ = Screen::Solo;
}

// Every new game starts unpaused with a short "Get ready" moment, so the
// player can look at the map before the snake sets off.
void App::beginCountdown() {
  paused_ = false;
  showing_ = Show::None;  // No wheel or slot machine left over from the last game.
  startCountdown_ = kStartCountdown;
}

// Ticks the countdown. True while the game should still hold still.
bool App::isCountingDown(float dt) {
  if (startCountdown_ <= 0.0f) return false;
  startCountdown_ -= dt;
  return true;
}

// Starts the current mode again (the R key): same course or same map.
void App::restartSolo() {
  if (soloIsParkour_) {
    startParkour(parkourLevel_);
  } else {
    startFreeplay();
  }
}

// ===========================================================================
// Main menu
// ===========================================================================

// Draws the back story (Thoughts/story.txt) in a panel beside the menu buttons.
void App::drawStory(Rectangle panel) const {
  // `static` here means the array is made once, not again on every call.
  // Two string literals written next to each other are joined into one.
  static const char* kParagraphs[] = {
      "Under the neon glow of the All-In Anaconda, Salazar the emerald boa pushed his "
      "entire fortune across the table. \"All in,\" he hissed, only to watch a rival cobra "
      "lay down an unbeatable hand. The loss forced him to pay 1,000,000 Snake Dollars in "
      "damages, stripping him of everything he owned.",
      "Tossed out with nothing left to lose, Salazar spotted a single tarnished chip beneath "
      "his coils. He slithered straight back through the doors, determined to gamble his "
      "way back and win every last Snake Dollar he lost."};

  // The text sits 16 pixels inside the panel on every side.
  drawPanel(panel);
  const int x = static_cast<int>(panel.x) + 16;
  const int width = static_cast<int>(panel.width) - 32;
  int y = static_cast<int>(panel.y) + 16;

  DrawText("The Debt", x, y, theme::kHeadingSize, theme::kAccent);
  y += theme::kHeadingSize + 12;

  // A range-based for: `paragraph` is each element of the array in turn.
  // drawTextWrapped returns where its text ended, so the next paragraph
  // starts just below, with a 10 pixel gap.
  for (const char* paragraph : kParagraphs) {
    y = drawTextWrapped(paragraph, x, y, width, theme::kSmallSize, theme::kText) + 10;
  }
}

// The main menu screen: title, story and the four buttons.
void App::runMainMenu() {
  // Title and slogan, centred across the screen.
  const int centerX = kScreenWidth / 2;
  drawTextCentered("ALL-IN ANACONDA", centerX, 90, theme::kTitleSize, theme::kAccent);
  drawTextCentered("Eat, grow, don't byte yourself.", centerX, 170, theme::kTextSize,
                   theme::kTextDim);
  drawStory({40, 240, 400, 380});

  // Four buttons, one under the other.
  const Rectangle freeplayButton = {480, 280, 320, 52};
  const Rectangle parkourButton = {480, 348, 320, 52};
  const Rectangle mapMakerButton = {480, 416, 320, 52};
  const Rectangle quitButton = {480, 484, 320, 52};

  botPlaying_ = false;  // A game started from the menu is played by the player.

  // The buttons are "immediate mode": drawButton draws the button and also
  // returns true if it was clicked this frame, so each `if` is the click handler.
  if (drawButton(freeplayButton, "Freeplay")) startFreeplay();
  if (drawButton(parkourButton, "Parkour")) startParkour(0);
  if (drawButton(mapMakerButton, "Map Maker")) {
    // Open the map maker with a fresh copy of the current map to draw on.
    editor_ = MapEditor(customMap_);
    screen_ = Screen::MapEditor;
  }
  if (drawButton(quitButton, "Quit")) wantsToQuit_ = true;

  // TextFormat works like printf: each %d is replaced by the next number. The
  // text it returns only stays valid for a short time, so it is used at once.
  const char* mapLine = TextFormat("Current map: %d x %d  (change it in the Map Maker)",
                                   customMap_.width(), customMap_.height());
  drawTextCentered(mapLine, centerX, 572, theme::kSmallSize, theme::kTextDim);
}

// ===========================================================================
// Map maker
// ===========================================================================

// The map maker screen. The editor does the work; this only reacts when the
// player leaves it with "Play Freeplay" or "Back to menu".
void App::runMapEditor() {
  const MapEditor::Action action = editor_.updateAndDraw();
  if (action == MapEditor::Action::None) return;

  // Keep the drawing only if it can actually be played on.
  if (MapEditor::isPlayable(editor_.map())) customMap_ = editor_.map();

  if (action == MapEditor::Action::Play) {
    startFreeplay();
  } else {
    screen_ = Screen::MainMenu;
  }
}

// ===========================================================================
// Freeplay and Parkour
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
    restartSolo();
    return;
  }
  updateBotKeys();

  // A finished game no longer updates.
  const GameStatus status = game_.status();
  if (status == GameStatus::Won || status == GameStatus::Lost) {
    // After a Parkour win, N moves on to the next course.
    if (soloIsParkour_ && status == GameStatus::Won && IsKeyPressed(KEY_N)) {
      startParkour(parkourLevel_ + 1);
    }
    return;
  }

  // A wheel or slot machine result is being shown: only its clock runs.
  if (showing_ != Show::None) {
    updateShow(dt);
    return;
  }

  // P switches the pause on and off. Nothing below runs while paused.
  if (IsKeyPressed(KEY_P)) paused_ = !paused_;
  if (paused_) return;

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
}

// Developer testing only (the game must be started with --bot): B hands the
// snake to the bot or takes it back, Tab changes how fast the bot's game runs.
void App::updateBotKeys() {
  if (!developerMode_) return;
  if (IsKeyPressed(KEY_B)) botPlaying_ = !botPlaying_;
  if (botPlaying_ && IsKeyPressed(KEY_TAB)) {
    // Go up one speed step, or back to x1 after the fastest.
    if (botSpeed_ >= kMaxBotSpeed) {
      botSpeed_ = 1;
    } else {
      botSpeed_ = botSpeed_ * kBotSpeedStep;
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
      if (botThinkTimer_ < kBotThinkTime) return;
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

    // Stop early when the game has ended.
    if (game_.status() == GameStatus::Won || game_.status() == GameStatus::Lost) break;
  }
}

// A strip along the bottom of `area` saying that the bot is in control.
void App::drawBotBanner(Rectangle area) const {
  if (!botPlaying_) return;

  // The strip is 32 pixels high and as wide as the area.
  const Rectangle strip = {area.x, area.y + area.height - 32, area.width, 32};
  DrawRectangleRec(strip, Fade(BLACK, 0.75f));

  const char* text = TextFormat("BOT PLAYING  x%d      B: take over      Tab: speed", botSpeed_);
  const int centerX = static_cast<int>(area.x + area.width / 2);
  const int textY = static_cast<int>(strip.y) + 8;
  drawTextCentered(text, centerX, textY, theme::kSmallSize, theme::kAccent);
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
}

// The player chose what the slot machine should raise.
void App::startSlotShow(SlotTarget target) {
  slotResult_ = game_.spinSlot(target);
  showing_ = Show::Slot;
  showTimer_ = 0.0f;
}

// How long the current show lasts, in seconds.
float App::showLength() const {
  if (showing_ == Show::Slot) return kSlotSpinTime + kResultTime;
  // Keeping the money spins nothing, so only the result is shown.
  if (roundResult_.choice == RoundChoice::Keep) return kResultTime;
  return kWheelSpinTime + kResultTime;
}

// Runs the clock of the show. Space or Enter skips to the end of it.
void App::updateShow(float dt) {
  showTimer_ += dt;
  const bool skip = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER);
  if (skip || showTimer_ >= showLength()) showing_ = Show::None;
}

// The round-end screen: this round's money, the wheel, and Keep / Red /
// Black / Green. After a choice it shows the wheel spinning and the result.
void App::drawRoundScreen() {
  // This screen covers the whole picture.
  DrawRectangle(0, 0, kScreenWidth, kScreenHeight, theme::kBackground);
  const int centerX = kScreenWidth / 2;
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
  drawTextCentered(TextFormat("Round %d", roundNumber), centerX, 30, theme::kTextSize,
                   theme::kTextDim);
  drawTextCentered(formatNumber(money).c_str(), centerX, 58, 48, theme::kAccent);

  if (choosing) {
    drawRouletteWheel(wheelCenter, wheelRadius, 0.0f, -1);

    // Four cards in a row. Each shows what the player would walk away with.
    const RoundChoice choices[kRoundChoiceCount] = {RoundChoice::Keep, RoundChoice::Red,
                                                    RoundChoice::Black, RoundChoice::Green};
    const Color fills[kRoundChoiceCount] = {theme::kButton, pocketPaint(PocketColor::Red),
                                            pocketPaint(PocketColor::Black),
                                            pocketPaint(PocketColor::Green)};
    for (int i = 0; i < kRoundChoiceCount; i++) {
      const Rectangle card = {150.0f + i * 248.0f, 540.0f, 230.0f, 120.0f};
      const int winAmount = static_cast<int>(money * roundPayout(choices[i]));
      const std::string title = std::to_string(i + 1) + "  " + roundChoiceName(choices[i]);
      const std::string amount = "Win " + formatNumber(winAmount);
      if (drawChoiceCard(card, title.c_str(), amount.c_str(), theme::kTextSize, fills[i])) {
        startRoundShow(choices[i]);
      }
    }
    return;
  }

  // --- After the choice ---
  const bool kept = roundResult_.choice == RoundChoice::Keep;
  const bool spinning = !kept && showTimer_ < kWheelSpinTime;

  // The wheel turns four times and then on to the winning pocket. It starts
  // fast and slows down: `progress` runs from 0 to 1, and the "ease out"
  // formula below covers most of the distance early.
  float progress = showTimer_ / kWheelSpinTime;
  if (progress > 1.0f) progress = 1.0f;
  const float remaining = 1.0f - progress;
  const float eased = 1.0f - remaining * remaining * remaining;
  const float finalRotation = 4 * 360.0f + wheelRotationFor(roundResult_.pocket);

  if (kept) {
    drawRouletteWheel(wheelCenter, wheelRadius, 0.0f, -1);
  } else if (spinning) {
    drawRouletteWheel(wheelCenter, wheelRadius, finalRotation * eased, -1);
  } else {
    drawRouletteWheel(wheelCenter, wheelRadius, finalRotation, roundResult_.number);
  }

  if (spinning) {
    const std::string onWhat = std::string("On ") + roundChoiceName(roundResult_.choice);
    drawTextCentered(onWhat.c_str(), centerX, 570, theme::kHeadingSize, theme::kTextDim);
    return;
  }

  // The result: what happened, and what it did to the player's money.
  std::string headline = "KEPT";
  if (!kept) {
    const PocketColor landed = pocketColor(roundResult_.number);
    const char* colorName = "Black";
    if (landed == PocketColor::Red) colorName = "Red";
    if (landed == PocketColor::Green) colorName = "Green";
    headline = std::string(colorName) + " " + std::to_string(roundResult_.number);
  }
  std::string moneyLine = "Banked " + formatNumber(roundResult_.banked);
  Color color = theme::kGood;
  if (!roundResult_.won) {
    moneyLine = "Lost " + formatNumber(roundResult_.roundMoney);
    color = theme::kBad;
  }
  drawTextCentered(headline.c_str(), centerX, 540, 60, color);
  drawTextCentered(moneyLine.c_str(), centerX, 612, theme::kHeadingSize, theme::kTextDim);
}

// The Jackpot Apple screen: pick Coin value or Percentage (the chance that
// Snake Dollars appear), then watch the three reels stop one by one.
void App::drawSlotScreen() {
  DrawRectangle(0, 0, kScreenWidth, kScreenHeight, theme::kBackground);
  const int centerX = kScreenWidth / 2;
  drawTextCentered("JACKPOT APPLE", centerX, 70, 40, theme::kAccent);

  // Step 1: two big cards showing the current value of each choice.
  if (showing_ != Show::Slot) {
    const Rectangle valueCard = {210.0f, 170.0f, 416.0f, 260.0f};
    const Rectangle percentCard = {654.0f, 170.0f, 416.0f, 260.0f};
    const char* valueNow = TextFormat("x%.2f", game_.nextRoundCoinValue());
    if (drawChoiceCard(valueCard, "1  Coin value", valueNow, 84, theme::kPanel)) {
      startSlotShow(SlotTarget::CoinValue);
    }
    const char* percentNow = TextFormat("%d%%", game_.percentage());
    if (drawChoiceCard(percentCard, "2  Percentage", percentNow, 84, theme::kPanel)) {
      startSlotShow(SlotTarget::Percentage);
    }
    drawTextCentered("Pick one to spin for", centerX, 470, theme::kHeadingSize, theme::kTextDim);
    return;
  }

  // Step 2: the reels. Reel 0 stops first, then reel 1, then reel 2.
  const bool allStopped = showTimer_ >= kSlotSpinTime;
  for (int reel = 0; reel < kSlotReels; reel++) {
    const Rectangle box = {330.0f + reel * 210.0f, 170.0f, 200.0f, 230.0f};
    const float stopTime = kSlotSpinTime * (reel + 1) / kSlotReels;
    const bool stopped = showTimer_ >= stopTime;

    // A reel that is still spinning flips through the symbols quickly.
    int symbol = slotResult_.reels[reel];
    if (!stopped) symbol = (static_cast<int>(showTimer_ * 14.0f) + reel) % kSlotSymbols;
    drawSlotReel(box, symbol, stopped, allStopped);
  }
  if (!allStopped) return;

  // Step 3: the result. Every spin wins something; matching reels win more.
  const char* headline = "SMALL WIN";
  if (slotResult_.outcome == SlotOutcome::Pair) headline = "PAIR";
  if (slotResult_.outcome == SlotOutcome::Triple) headline = "JACKPOT";

  std::string line;
  if (slotResult_.target == SlotTarget::CoinValue) {
    line = TextFormat("Coins pay x%.2f next round", game_.nextRoundCoinValue());
  } else {
    line = TextFormat("Coin chance is now %d%%", game_.percentage());
  }
  drawTextCentered(headline, centerX, 450, 60, theme::kGood);
  drawTextCentered(line.c_str(), centerX, 524, theme::kHeadingSize, theme::kTextDim);
}

// Draws the game screen: board, side panel, and any message on top.
void App::drawSolo() {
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

  drawBoard(game_, kSoloBoardArea);

  // The side panel's heading names the mode. Levels count from 0 in the
  // code, so 1 is added for the player.
  const char* title = "Freeplay";
  if (soloIsParkour_) {
    title = TextFormat("Parkour %d: %s", parkourLevel_ + 1, parkourLevelName(parkourLevel_));
  }
  drawGameHud(game_, kSoloHudArea, title);
  drawBotBanner(kSoloBoardArea);

  // At most one message or menu is drawn over the board.
  switch (game_.status()) {
    case GameStatus::Won:
      if (soloIsParkour_) {
        drawOverlay(kSoloBoardArea, "YOU WIN!", theme::kGood,
                    "N: next course    R: play again    Esc: menu");
      } else {
        drawOverlay(kSoloBoardArea, "DEBT CLEARED!", theme::kGood,
                    "Salazar is back in the game.    R: play again    Esc: menu");
      }
      break;
    case GameStatus::Lost:
      // Only Parkour can be lost; a Freeplay crash costs Snake Dollars instead.
      drawOverlay(kSoloBoardArea, "GAME OVER", theme::kBad, "R: try again    Esc: menu");
      break;
    default:
      // The game is running: show "paused" or "get ready" if either applies.
      if (paused_) {
        drawOverlay(kSoloBoardArea, "PAUSED", theme::kText, "P: continue");
      } else if (startCountdown_ > 0.0f) {
        drawOverlay(kSoloBoardArea, "GET READY", theme::kAccent, "Pick your first turn");
      }
      break;
  }
}
