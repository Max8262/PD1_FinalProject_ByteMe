#include "app/app.h"

#include <algorithm>
#include <vector>

#include "core/game_config.h"
#include "core/game_modes.h"
#include "raylib.h"
#include "ui/board_view.h"
#include "ui/hud.h"
#include "ui/theme.h"
#include "ui/widgets.h"

namespace {

// --- Screen layout (pixels) ---
const Rectangle kSoloBoardArea = {20, 20, 680, 680};
const Rectangle kSoloHudArea = {720, 20, 540, 680};

const Rectangle kCompPlayerArea = {20, 60, 450, 450};
const Rectangle kCompBotArea = {490, 60, 450, 450};
const Rectangle kCompMessageArea = {20, 530, 920, 170};
const Rectangle kCompHudArea = {960, 20, 300, 680};

const int kDefaultMapSize = 20;
const int kMinCompSize = 8;  // Smaller halves leave no room to play.
const float kMaxFrameTime = 0.1f;
const float kStartCountdown = 1.5f;  // Seconds of "Get ready" before a game moves.

// Direction keys pressed this frame (WASD or arrows), in a fixed order.
std::vector<Direction> pressedDirections() {
  std::vector<Direction> pressed;
  if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) pressed.push_back(Direction::Up);
  if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) pressed.push_back(Direction::Down);
  if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) pressed.push_back(Direction::Left);
  if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) pressed.push_back(Direction::Right);
  return pressed;
}

// Darkens an area and writes a headline with one line of help under it.
void drawOverlay(Rectangle area, const char* headline, Color headlineColor, const char* help) {
  DrawRectangleRec(area, Fade(BLACK, 0.65f));
  const int centerX = static_cast<int>(area.x + area.width / 2);
  const int centerY = static_cast<int>(area.y + area.height / 2);
  drawTextCentered(headline, centerX, centerY - 50, 48, headlineColor);
  drawTextCentered(help, centerX, centerY + 14, theme::kTextSize, theme::kText);
}

}  // namespace

App::App()
    : customMap_(GameMap::fromShape(MapShape::Rectangle, kDefaultMapSize, kDefaultMapSize)),
      editor_(customMap_) {}

void App::frame() {
  // A long pause (dragging the window, a slow frame) must not make the
  // snake jump many cells at once.
  const float dt = std::min(GetFrameTime(), kMaxFrameTime);

  BeginDrawing();
  ClearBackground(theme::kBackground);
  switch (screen_) {
    case Screen::MainMenu:  runMainMenu(); break;
    case Screen::MapEditor: runMapEditor(); break;
    case Screen::Solo:      runSolo(dt); break;
    case Screen::Comp:      runComp(dt); break;
  }
  EndDrawing();
}

// ===========================================================================
// Starting games
// ===========================================================================

void App::startFreeplay() {
  game_ = std::make_unique<Game>(makeFreeplaySetup(customMap_));
  soloIsParkour_ = false;
  beginCountdown();
  screen_ = Screen::Solo;
}

void App::startParkour(int level) {
  parkourLevel_ = level % parkourLevelCount();
  game_ = std::make_unique<Game>(makeParkourSetup(parkourLevel_));
  soloIsParkour_ = true;
  beginCountdown();
  screen_ = Screen::Solo;
}

void App::startComp() {
  // The match uses the size of the player's map, cut along the diagonal.
  const int width = std::max(kMinCompSize, customMap_.width());
  const int height = std::max(kMinCompSize, customMap_.height());
  match_ = std::make_unique<CompMatch>(width, height);
  beginCountdown();
  screen_ = Screen::Comp;
}

// Every new game starts unpaused with a short "Get ready" moment, so the
// player can look at the map before the snake sets off.
void App::beginCountdown() {
  paused_ = false;
  startCountdown_ = kStartCountdown;
}

// Ticks the countdown. True while the game should still hold still.
bool App::isCountingDown(float dt) {
  if (startCountdown_ <= 0.0f) return false;
  startCountdown_ -= dt;
  return true;
}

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

// The back story (Thoughts/story.txt), shown beside the menu buttons.
void App::drawStory(Rectangle panel) const {
  static const char* kParagraphs[] = {
      "Under the neon glow of the All-In Anaconda, Salazar the emerald boa pushed his "
      "entire fortune across the table. \"All in,\" he hissed, only to watch a rival cobra "
      "lay down an unbeatable hand. The loss forced him to pay 1,000,000 Snake Dollars in "
      "damages, stripping him of everything he owned.",
      "Tossed out with nothing left to lose, Salazar spotted a single tarnished chip beneath "
      "his coils. He slithered straight back through the doors, determined to gamble his "
      "way back and win every last Snake Dollar he lost."};

  drawPanel(panel);
  const int x = static_cast<int>(panel.x) + 16;
  const int width = static_cast<int>(panel.width) - 32;
  int y = static_cast<int>(panel.y) + 16;

  DrawText("The Debt", x, y, theme::kHeadingSize, theme::kAccent);
  y += theme::kHeadingSize + 12;
  for (const char* paragraph : kParagraphs) {
    y = drawTextWrapped(paragraph, x, y, width, theme::kSmallSize, theme::kText) + 10;
  }
}

void App::runMainMenu() {
  const int centerX = kScreenWidth / 2;
  drawTextCentered("ALL-IN ANACONDA", centerX, 90, theme::kTitleSize, theme::kAccent);
  drawTextCentered("Eat, grow, don't byte yourself.", centerX, 170, theme::kTextSize,
                   theme::kTextDim);
  drawStory({40, 240, 400, 380});

  const float buttonWidth = 320;
  const float buttonHeight = 52;
  const float buttonX = centerX - buttonWidth / 2;
  float y = 250;
  auto nextButton = [&](const char* label) {
    const bool clicked = drawButton({buttonX, y, buttonWidth, buttonHeight}, label);
    y += buttonHeight + 16;
    return clicked;
  };

  if (nextButton("Freeplay")) startFreeplay();
  if (nextButton("Comp Mode  (vs Bot)")) startComp();
  if (nextButton("Parkour")) startParkour(0);
  if (nextButton("Map Maker")) {
    editor_ = MapEditor(customMap_);
    screen_ = Screen::MapEditor;
  }
  if (nextButton("Quit")) wantsToQuit_ = true;

  drawTextCentered(TextFormat("Current map: %d x %d  (change it in the Map Maker)",
                              customMap_.width(), customMap_.height()),
                   centerX, static_cast<int>(y) + 20, theme::kSmallSize, theme::kTextDim);
}

// ===========================================================================
// Map maker
// ===========================================================================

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

void App::runSolo(float dt) {
  updateSolo(dt);
  if (screen_ == Screen::Solo) drawSolo();  // The update may have left the screen.
}

void App::updateSolo(float dt) {
  if (IsKeyPressed(KEY_ESCAPE)) {
    screen_ = Screen::MainMenu;
    return;
  }
  if (IsKeyPressed(KEY_R)) {
    restartSolo();
    return;
  }

  const GameStatus status = game_->status();
  if (status == GameStatus::Won || status == GameStatus::Lost) {
    // After a Parkour win, N moves on to the next course.
    if (soloIsParkour_ && status == GameStatus::Won && IsKeyPressed(KEY_N)) {
      startParkour(parkourLevel_ + 1);
    }
    return;
  }

  if (IsKeyPressed(KEY_P)) paused_ = !paused_;
  if (paused_) return;

  // The bet menu: 1 / 2 / 3 pick a tier. The game counts down the time to
  // decide, so it still needs its update.
  if (status == GameStatus::AwaitingBet) {
    if (IsKeyPressed(KEY_ONE)) game_->placeBet(BetTier::Safe);
    if (IsKeyPressed(KEY_TWO)) game_->placeBet(BetTier::HighRoller);
    if (IsKeyPressed(KEY_THREE)) game_->placeBet(BetTier::AllIn);
    game_->update(dt);
    return;
  }

  for (Direction direction : pressedDirections()) game_->steer(direction);
  if (isCountingDown(dt)) return;  // Turns pressed now are remembered.
  if (IsKeyPressed(KEY_M)) game_->triggerMolt();
  game_->update(dt);
}

// The bet menu that opens when a Jackpot Apple is eaten (keys 1 / 2 / 3, or
// click). The game is frozen while it is open.
void App::drawBetMenu() {
  const Rectangle panel = {110, 190, 500, 350};
  drawPanel(panel);
  const int centerX = static_cast<int>(panel.x + panel.width / 2);
  const float left = panel.x + 20;
  float y = panel.y + 18;

  drawTextCentered("PLACE A BET", centerX, static_cast<int>(y), theme::kHeadingSize,
                   theme::kAccent);
  y += 40;
  drawTextCentered("Win: Coin Value climbs the ladder.  Bad Beat: it drops.", centerX,
                   static_cast<int>(y), theme::kSmallSize, theme::kTextDim);
  y += 30;

  // One button per bet tier, with its odds and how many rungs are at stake.
  const BetTier tiers[kBetTierCount] = {BetTier::Safe, BetTier::HighRoller, BetTier::AllIn};
  for (int i = 0; i < kBetTierCount; i++) {
    const int winPercent = static_cast<int>(game_->betWinChance(tiers[i]) * 100.0f + 0.5f);
    const int rungs = betRungs(tiers[i]);
    const char* label = TextFormat("[%d]  %s    %d%%    %d rung%s", i + 1, betTierName(tiers[i]),
                                   winPercent, rungs, rungs == 1 ? "" : "s");
    if (drawButton({left, y, panel.width - 40, 48}, label)) game_->placeBet(tiers[i]);
    y += 58;
  }

  drawTextCentered(TextFormat("All-In: a Bad Beat also costs %d segments of your length.",
                              game_->allInStake()),
                   centerX, static_cast<int>(y), theme::kSmallSize, theme::kTextDim);
  y += 28;

  // Time left to decide.
  drawProgressBar({left, y, panel.width - 40, 10},
                  game_->betTimeLeft() / config::kBetDecisionTime, theme::kAccent);
  drawTextCentered("No pick in time = Safe Bet", centerX, static_cast<int>(y) + 16,
                   theme::kSmallSize, theme::kTextDim);
}

void App::drawSolo() {
  drawBoard(*game_, kSoloBoardArea);

  const char* title = "Freeplay";
  if (soloIsParkour_) {
    title = TextFormat("Parkour %d: %s", parkourLevel_ + 1, parkourLevelName(parkourLevel_));
  }
  drawGameHud(*game_, kSoloHudArea, title);

  switch (game_->status()) {
    case GameStatus::Won:
      if (soloIsParkour_) {
        drawOverlay(kSoloBoardArea, "YOU WIN!", theme::kGood,
                    "N: next course    R: play again    Esc: menu");
      } else {
        drawOverlay(kSoloBoardArea, "DEBT CLEARED!", theme::kGood,
                    "Salazar is back in the game.    R: play again    Esc: menu");
      }
      break;
    case GameStatus::AwaitingBet:
      drawBetMenu();
      break;
    case GameStatus::Lost:
      drawOverlay(kSoloBoardArea, soloIsParkour_ ? "GAME OVER" : "BUSTED", theme::kBad,
                  "R: try again    Esc: menu");
      break;
    default:
      if (paused_) {
        drawOverlay(kSoloBoardArea, "PAUSED", theme::kText, "P: continue");
      } else if (startCountdown_ > 0.0f) {
        drawOverlay(kSoloBoardArea, "GET READY", theme::kAccent, "Pick your first turn");
      }
      break;
  }
}

// ===========================================================================
// Comp mode
// ===========================================================================

void App::runComp(float dt) {
  updateComp(dt);
  if (screen_ == Screen::Comp) drawComp();
}

void App::updateComp(float dt) {
  if (IsKeyPressed(KEY_ESCAPE)) {
    screen_ = Screen::MainMenu;
    return;
  }
  if (IsKeyPressed(KEY_R)) {
    startComp();
    return;
  }
  if (match_->result() != CompResult::InProgress) return;

  // The reward choice pauses the match until the player decides.
  if (match_->playerMustChoose()) {
    if (IsKeyPressed(KEY_ONE)) match_->choosePlayerReward(RewardChoice::ExpandMap);
    if (IsKeyPressed(KEY_TWO)) match_->choosePlayerReward(RewardChoice::Jackpot);
    return;
  }

  if (IsKeyPressed(KEY_P)) paused_ = !paused_;
  if (paused_) return;

  for (Direction direction : pressedDirections()) match_->steerPlayer(direction);
  if (isCountingDown(dt)) return;
  match_->update(dt);
}

void App::drawComp() {
  // --- The two halves of the map, side by side ---
  drawTextCentered("YOU", static_cast<int>(kCompPlayerArea.x + kCompPlayerArea.width / 2), 24,
                   theme::kHeadingSize, theme::kGood);
  drawTextCentered("BOT", static_cast<int>(kCompBotArea.x + kCompBotArea.width / 2), 24,
                   theme::kHeadingSize, theme::kBad);
  drawBoard(match_->playerGame(), kCompPlayerArea);
  drawBoard(match_->botGame(), kCompBotArea);
  drawCompHud(*match_, kCompHudArea);

  // --- Message area: the reward choice, or the latest jackpot news ---
  drawPanel(kCompMessageArea);
  const float left = kCompMessageArea.x + 20;
  const float top = kCompMessageArea.y + 16;

  if (match_->playerMustChoose()) {
    DrawText("You ate a reward! What do you do with it?", static_cast<int>(left),
             static_cast<int>(top), theme::kTextSize, theme::kAccent);
    // Buttons do the same as the 1 and 2 keys.
    if (drawButton({left, top + 44, 420, 52}, "[1]  Expand my map")) {
      match_->choosePlayerReward(RewardChoice::ExpandMap);
    }
    if (drawButton({left + 440, top + 44, 420, 52}, "[2]  Put it in the jackpot and gamble")) {
      match_->choosePlayerReward(RewardChoice::Jackpot);
    }
  } else {
    DrawText("Latest:", static_cast<int>(left), static_cast<int>(top), theme::kTextSize,
             theme::kTextDim);
    const char* news = match_->news().empty() ? "Nobody has eaten a reward yet."
                                              : match_->news().c_str();
    DrawText(news, static_cast<int>(left), static_cast<int>(top) + 36, theme::kHeadingSize,
             theme::kText);
  }

  // --- End of match / pause ---
  const Rectangle boards = {kCompPlayerArea.x, kCompPlayerArea.y,
                            kCompBotArea.x + kCompBotArea.width - kCompPlayerArea.x,
                            kCompPlayerArea.height};
  switch (match_->result()) {
    case CompResult::PlayerWon:
      drawOverlay(boards, "YOU WIN!", theme::kGood, "R: rematch    Esc: menu");
      break;
    case CompResult::BotWon:
      drawOverlay(boards, "THE BOT WINS", theme::kBad, "R: rematch    Esc: menu");
      break;
    case CompResult::InProgress:
      if (paused_) {
        drawOverlay(boards, "PAUSED", theme::kText, "P: continue");
      } else if (startCountdown_ > 0.0f) {
        drawOverlay(boards, "GET READY", theme::kAccent, "Pick your first turn");
      }
      break;
  }
}
