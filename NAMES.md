# All-In Anaconda: name list

One agreed name for every important thing in the code. Use these exact names when asking any AI (or teammate) for a change, and ask it to keep them. If a name here and the code ever disagree, the code is right and this file needs updating.

## How names are written

| Kind | Style | Example |
| --- | --- | --- |
| Types (class, struct, enum) | `UpperCamelCase` | `GameMap`, `RoundChoice` |
| Functions and local variables | `lowerCamelCase` | `chooseRound`, `roundMoney` |
| Member variables | `lowerCamelCase_` (ends in `_`) | `roundMoney_` |
| Constants | `lowerCamelCase`, like any other variable (no `k` in front, no capitals) | `applesPerRound` |
| Tuning constants | inside `namespace config` | `config::baseCoinWorth` |
| Colours and font sizes | inside `namespace theme` | `theme::accentColor` |
| Enum values | `Type::Value` | `ItemType::Coin` |
| Files | `snake_case.h` / `.cpp` | `game_map.h` |

## Game words and their code names

What the player sees or what we say out loud, and the one name the code uses for it.

| We say | Code name | Where |
| --- | --- | --- |
| Snake Dollar, coin | `ItemType::Coin` | `core/item.h` |
| Apple, normal apple | `ItemType::Apple` | `core/item.h` |
| Jackpot Apple | `ItemType::JackpotApple` | `core/item.h` |
| Hot Streak (speed up) | `ItemType::SpeedUp`, `EffectType::SpeedUp` | `core/item.h`, `core/effects.h` |
| Cold Feet (speed down) | `ItemType::SpeedDown`, `EffectType::SpeedDown` | same |
| Crooked Dealer (inverted controls) | `ItemType::ReverseControl`, `EffectType::ReverseControl` | same |
| Double Cross (head swap) | `ItemType::HeadInversion` | `core/item.h` |
| Tarnished Chip (protection) | `ItemType::Protection`, `EffectType::Protection` | same |
| Back Door (portal) | `ItemType::Portal` | `core/item.h` |
| Chip Magnet | `ItemType::Magnet`, `EffectType::Magnet` | same |
| Invincible after a crash | `EffectType::Invincible` | `core/effects.h` |
| The Debt (the 1,000,000 goal) | `config::debt`, `GameRules::goalScore` | `core/game_config.h`, `core/game.h` |
| Banked money, Debt progress | `score_` / `score()` | `core/game.h` |
| The pot, this round's money | `roundMoney_` / `roundMoney()` | `core/game.h` |
| Day (the round number) | `roundNumber_` / `roundNumber()` | `core/game.h` |
| Crash count, money the last crash cost | `crashCount_` / `crashCount()`, `lastCrashLoss_` / `lastCrashLoss()` | `core/game.h` |
| The black screen after a crash | `blackoutTimer_`, `noticeCrash()` | `app/app.h` |
| Apples eaten this round | `applesThisRound_` / `applesThisRound()` | `core/game.h` |
| What a coin pays now | `coinValue()` (calls `coinWorth`) | `core/game.h`, `core/casino.h` |
| Coin boost (slot machine multiplier, kept all game) | `coinBoost_` / `coinBoost()` | `core/game.h` |
| The Percentage, coin spawn chance | `percentage_` / `percentage()` | `core/game.h` |
| Roulette choice | `RoundChoice` (`Keep`, `Red`, `Black`, `Green`) | `core/casino.h` |
| Result of the wheel | `RoundResult` | `core/casino.h` |
| Slot machine choice | `SlotTarget` (`CoinValue`, `Percentage`) | `core/casino.h` |
| Slot machine result | `SlotResult`, `SlotOutcome` (`NoMatch`, `Pair`, `Triple`) | `core/casino.h` |
| A crash | `handleCrash`, `CrashCause` (`OffMap`, `OwnBody`) | `core/game.cpp`, `core/game_stats.h` |
| The pickup message ("SPEED UP!") | `announcement_` / `announce()` | `core/game.h` |
| The map, the table | `GameMap`, `map_` | `core/game_map.h` |
| A cell | `Vec2i` (position), `Cell` (`Void`, `Floor`) | `core/grid_types.h`, `core/game_map.h` |
| Map shapes | `MapShape` (`Rectangle`, `Ellipse`, `Diamond`, `Cross`, `Ring`) | `core/game_map.h` |
| The side panel | "HUD", `drawGameHud` | `ui/hud.h` |
| How to play page | "intro page", `updateAndDrawIntroPage` | `ui/intro_page.h` |
| The test bot | `AutoPlayer`, `chooseBotDirection` | `core/auto_player.h`, `core/bot.h` |

## Types

| Type | What it is | File |
| --- | --- | --- |
| `Game` | One running game: map, snake, items and all the rules | `core/game.h` |
| `GameRules` | Settings of a game: `coinsOnMap`, `applesOnMap`, `goalScore`, `moveInterval` | `core/game.h` |
| `GameSetup` | What a game starts from: `map`, `rules` | `core/game.h` |
| `GameStatus` | `Running`, `AwaitingRoundChoice`, `AwaitingSlotChoice`, `Won` | `core/game.h` |
| `GameMap` | The grid of cells | `core/game_map.h` |
| `Snake` | The body cells and the heading | `core/snake.h` |
| `Item` | One thing on the map: `type`, `position`, `expires`, `lifetime`, `linkId` | `core/item.h` |
| `ItemType` | The ten kinds of item | `core/item.h` |
| `EffectType` | The six timed effects (plus `Count`) | `core/effects.h` |
| `EffectTimers` | One countdown per effect | `core/effects.h` |
| `Vec2i` | A grid position `{x, y}` | `core/grid_types.h` |
| `Direction` | `Up`, `Down`, `Left`, `Right` | `core/grid_types.h` |
| `RoundChoice`, `RoundResult` | The roulette choice and what came of it | `core/casino.h` |
| `PocketColor` | `Green`, `Red`, `Black` | `core/casino.h` |
| `SlotTarget`, `SlotOutcome`, `SlotResult` | The slot machine choice and result | `core/casino.h` |
| `GameStats` | Counters for the playtest tool | `core/game_stats.h` |
| `CrashCause` | What the snake crashed into | `core/game_stats.h` |
| `AutoPlayer`, `BotOptions` | The test bot and its switches | `core/auto_player.h`, `core/bot.h` |
| `App` | The window's screens and input | `app/app.h` |
| `MapEditor` | The Map Maker screen | `ui/map_editor.h` |
| `NumberField` | A box to type a number into | `ui/widgets.h` |
| `BoardLayout` | Where the map sits on screen: `cellSize`, `originX`, `originY` | `ui/board_view.h` |
| `IntroAction` | `None`, `Start`, `Back` | `ui/intro_page.h` |

## The Game class (`core/game.h`)

**What the app calls**

| Function | Does |
| --- | --- |
| `steer(Direction)` | A direction key was pressed |
| `update(float dt)` | Advance the game by `dt` seconds |
| `chooseRound(RoundChoice)` | Answer the roulette screen; returns a `RoundResult` |
| `spinSlot(SlotTarget)` | Answer the slot machine screen; returns a `SlotResult` |

**What the app reads**

`map()`, `snake()`, `items()`, `effects()`, `rules()`, `status()`, `score()`, `coinValue()`, `roundMoney()`, `roundNumber()`, `applesThisRound()`, `coinBoost()`, `percentage()`, `elapsedSeconds()`, `hasAnnouncement()`, `announcement()`, `announcementAge()`, `crashCount()`, `lastCrashLoss()`, `stats()`

**Private functions**

| Function | Does |
| --- | --- |
| `step()` | Move the snake one cell; handle crashes and pickups |
| `currentMoveInterval()` | Seconds between steps right now |
| `handleCrash(CrashCause)` | The snake crashed |
| `respawnAtCenter()` | Put the snake back in the middle, invincible for a moment |
| `checkWinCondition()` | Win when `score_` reaches `goalScore` |
| `collectItem(int index)` | The head reached an item |
| `collectCoin()` | A Snake Dollar was eaten |
| `eatApple()` | An apple was eaten |
| `usePortal(int linkId)` | The head entered a Back Door |
| `attractNearbyCoins()` | Chip Magnet pulls Snake Dollars in |
| `spawnItem(type, expires, lifetime)` | Put an item on a free cell |
| `spawnRandomBooster()`, `spawnPortalPair()`, `addPortal()` | Make boosters appear |
| `updateItemLifetimes(dt)`, `updateSpawning(dt)` | Run every frame |
| `removeJackpotApples()` | Takes Jackpot Apples off the map (day end, crash) |
| `findItemAt(cell)`, `countItems(type)`, `freeCells()` | Look things up |
| `findSpawnCell()`, `pickOpenDirection(from)` | Where and which way the snake starts |
| `announce(text)` | Set the pickup message |

**Member variables**

`map_`, `rules_`, `snake_`, `items_`, `effects_`, `status_`, `stats_`, `score_`, `roundMoney_`, `roundNumber_`, `applesThisRound_`, `coinBoost_`, `percentage_`, `nextPortalLinkId_`, `crashCount_`, `lastCrashLoss_`, `elapsedSeconds_`, `moveTimer_`, `boosterTimer_`, `coinTimer_`, `announcement_`, `announcementAge_`

## Other classes

| Class | Functions |
| --- | --- |
| `Snake` | `reset`, `head`, `body`, `length`, `direction`, `setDirection`, `queueTurn`, `hasQueuedTurn`, `applyQueuedTurn`, `nextHeadPosition`, `advanceTo`, `moveHeadTo`, `grow`, `shrink`, `reverse`, `occupies`, `headHitsBody` |
| `GameMap` | `fromShape`, `width`, `height`, `center`, `inBounds`, `at`, `set`, `isWalkable`, `count`, `reachableFloorCount`, `isFloorConnected`, `deadEndCells` |
| `EffectTimers` | `start`, `clear`, `active`, `remaining`, `fraction`, `update` |
| `AutoPlayer` | `chooseKey`, `chooseRound`, `chooseSlotTarget`, `playMoves`, `play` |
| `App` | `frame`, `wantsToQuit`, `watchBot`, `unloadSounds`; members `screen_`, `game_`, `customMap_`, `editor_`, `paused_`, `startCountdown_`, `showing_`, `showTimer_`, `roundResult_`, `slotResult_`, `betWonSound_`, `crashSound_`, `tickSound_`, `coinSound_`, `seenCoins_`, `celebrationSound_`, `celebrated_`, `lastTickPocket_`, `music_`, `musicVolume_`, `bettingMusic_`, `bettingVolume_`, `menuMusic_`, `menuVolume_`, `slotMusic_`, `slotVolume_`, `blackoutTimer_`, `seenCrashes_`, `developerMode_`, `bot_`, `botPlaying_`, `botSpeed_`, `botThinkTimer_` |

## Free functions

| Area | Functions | File |
| --- | --- | --- |
| Gambling maths | `debtTier`, `coinWorth`, `pocketColor`, `roundChoiceName`, `roundPayout`, `roundWinnings`, `playRound`, `spinSlotMachine` | `core/casino.h` |
| Random numbers | `seedRandom`, `randomInt`, `randomChance` | `core/random.h` |
| Names shown on screen | `itemName`, `effectName`, `shapeName` | `core/item.h`, `core/effects.h`, `core/game_map.h` |
| Starting a game | `makeFreeplaySetup` | `core/game_modes.h` |
| Grid helpers | `toVector`, `opposite`, `manhattanDistance` | `core/grid_types.h` |
| Board drawing | `drawBoard`, `drawMapCells`, `drawItemIcon`, `computeBoardLayout`, `cellRectangle`, `cellAtPoint`, `effectColor` | `ui/board_view.h` |
| Gambling screens | `drawRouletteWheel`, `wheelRotationFor`, `pocketPaint`, `drawSlotReel`, `drawChoiceCard` | `ui/casino_view.h` |
| Side panel | `drawGameHud` | `ui/hud.h` |
| Intro page | `updateAndDrawIntroPage` | `ui/intro_page.h` |
| Shared UI pieces | `drawButton`, `drawTextCentered`, `drawTextWrapped`, `drawPanel`, `drawProgressBar`, `formatNumber` | `ui/widgets.h` |

## Tuning constants (`core/game_config.h`, all inside `config::`)

| Constant | Value | Meaning |
| --- | --- | --- |
| `startLength` | 3 | Snake segments at the start of a game and of every round |
| `debt` | 1,000,000 | Snake Dollars needed to win |
| `debtTiers`, `debtTierSize` | 10, 100,000 | The Debt in ten equal parts |
| `baseCoinWorth` | 400 | What a Snake Dollar pays at the start |
| `coinWorthGrowth` | 1.1 | Pay rise per Debt tier |
| `applesPerRound` | 20 | Apples that end a round |
| `appleSpeedGain` | 0.05 | Each apple eaten this round makes the snake this much faster |
| `jackpotSpawnChance` | 1/90 | Chance each second that a Jackpot Apple appears (about one every 90 s) |
| `colorPayout` | 2 | Red or Black multiplies the pot |
| `greenPayout` | 45 | Green 0 multiplies the pot |
| `startPercentage`, `maxPercentage` | 15, 100 | The Percentage at the start and its limit |
| `coinSpawnInterval` | 1 s | Time between two rolls of the Percentage |
| `maxCoinsOnMap` | 5 | Most Snake Dollars on the map |
| `slotSmallBoost`, `slotPairBoost`, `slotTripleBoost` | 1.3, 1.6, 2 | What the coin boost is multiplied by, by slot result |
| `maxCoinBoost` | 1000 | The coin boost never goes above this |
| `slotSmallPercent`, `slotPairPercent`, `slotTriplePercent` | 3, 6, 9 | Percentage points by slot result |
| `boosterSpawnInterval`, `boosterLifetime`, `maxBoosters` | 4 s, 12 s, 4 | Booster spawning |
| `speedDuration`, `speedUpFactor`, `speedDownFactor` | 6 s, 0.6, 1.6 | Hot Streak and Cold Feet |
| `reverseDuration` | 6 s | Crooked Dealer |
| `protectionDuration` | 15 s | Tarnished Chip |
| `respawnInvincibility` | 3 s | Invincible after a crash |
| `magnetDuration`, `magnetRadius` | 8 s, 3 cells | Chip Magnet |
| `portalBaseDistance` | 4 cells | Smallest gap between two Back Doors |
| `announcementDuration` | 2.5 s | How long a pickup message shows |

Also in `core/game.h` (`GameRules`): `coinsOnMap` = 2, `applesOnMap` = 3, `moveInterval` = 0.20 s.

## Names that no longer exist

Do not use these; they were removed. If an AI suggests one, it is working from an old version.

`DeathCause` (now `CrashCause`), `handleFatalCollision` (now `handleCrash`), `attractNearbyFood` (now `attractNearbyCoins`), `kMinSnakeLength`, `kCrashRoundDivisor`, `wheelNumber`, `RoundResult::number` (the wheel has no numbers now), `roundCoinValue_`, `nextRoundCoinValue_` (now one `coinBoost_`), `applesPerJackpot`, `applesTowardJackpot_` (Jackpot Apples are a 1-in-90 roll each second now), every other name starting with `k` (constants are now written in capitals: `kStartLength` is `startLength`), `rules.boosters`, `XpOrb`, `level_`, `xp_`, VIP Points, `BetTier`, `placeBet`, `coinRung_`, Safe Bet / High Roller / All-In, `AwaitingBet`, `triggerMolt`, Shed Skin, `CloudyEye`, `MineImmunity`, hunger, `Cell::Corrupted`, Bouncers, `Cell::Wall`, Parkour, `makeParkourSetup`, `CompMatch`, Comp mode, `GameStatus::Lost`, `rules.casino`, `rules.finiteCoins`, map events (`rotateMap`, `transformMap`, `expandMap`), Chance Apples.
