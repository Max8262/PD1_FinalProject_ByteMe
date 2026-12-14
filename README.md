# All in Anaconda

<!--
Program Design (I) — Final Project (Snake) · NCKU CSIE
HOW TO USE THIS TEMPLATE:
  1. Rename this file to README.md and put it at the root of your GitHub repo.
  2. Replace every <...> placeholder with your own content.
  3. Delete the hint lines in (parentheses) and these comment blocks before you submit.
  4. Everything in this file MUST be written in English.
-->

Go ALL IN!

## Team

| Student ID | Contribution (parts worked on) |
| --- | --- |
| F74156144 | <Programming, PRD writing, > |
| F74151649 | <Programming, Sound, Betting System Design> |


## Links

- **Playable game (itch.io):** <https://your-game.itch.io/...>
- **5-minute code walkthrough video:** <https://... (unlisted YouTube or Google Drive)>
- **1-minute showcase video:** <https://...>

## About the Game

<One short paragraph: what your game is, and what makes it fun or different.>

## How to Build and Run

- **Language:** C / C++
- **Compiler / tools:** g++ (C++17), GNU make, Raylib
- **Platform tested on:** Windows 11

**Build**

```
make                 (builds all_in_anaconda.exe)
make test            (optional: runs the game-logic tests, no window needed)
make web             (optional: browser build into build/web, needs emscripten)
```

**Run**

```
./all_in_anaconda.exe            (or: make run)
```

The Makefile expects Raylib in `C:/raylib/raylib/src` (the default of the Raylib
Windows installer, which also ships the `w64devkit` compiler). If yours is
elsewhere, pass the folder that holds `raylib.h` and `libraylib.a`:
`make RAYLIB_PATH=/path/to/raylib/src`.

**Code layout**

| Folder | What it is |
| --- | --- |
| `src/core` | Game-logic library (`libanaconda_core.a`): map, snake, items, effects, rules, bot. No graphics. |
| `src/ui` | Drawing library (`libanaconda_ui.a`): board, HUD, widgets, map maker. Uses Raylib. |
| `src/app`, `main.cpp` | The application: window, screens, keyboard input. |
| `tests` | Headless tests for the game-logic library. |

## Controls

- **Move:** W / A / S / D or the arrow keys  (up / left / down / right)
- **1 / 2 / 3 / 4:** Keep / Red / Black / Green 0 on the roulette wheel when a round ends after 20 apples (Freeplay)
- **1 / 2:** spin the slot machine for coin value / coin spawn chance after eating a Jackpot Apple (Freeplay)
- **Space or Enter:** skip the wheel or slot machine animation
- **P:** pause  ·  **R:** restart  ·  **Esc:** back to the menu
- **N:** next course after winning a Parkour course
- **F11:** borderless full screen. The window can also be resized; the game scales to fit.
- **Map Maker:** left mouse draws floor, right mouse erases

**Developer testing**

Start the game with `./all_in_anaconda.exe --bot` to watch a bot play Freeplay.
In that mode only, **B** hands the snake to the bot or takes it back and **Tab**
changes its speed (x1 / x4 / x16). Players starting the game normally never see the bot.

**Playtest bot**

`make playtest` lets a bot play every mode without a window (`make playtest GAMES=20`
for more games per setup). It prints win/loss numbers per mode, a checklist of how
often each mechanic happened, and any broken game rule together with the seed of the
game it happened in (the same `GAMES` value replays the same games). Source:
`tools/playtest.cpp`.

## Features

### Basic Part

- **Map system:** <briefly describe it — map size input (min 5), the 2D grid, food & obstacles placed with rand(), and your win/lose conditions.>
- **Booster system:** <describe Speed Booster, Size Reducer, and Extra Life — how they appear and what they do.>

### Extra Part

<List what you added beyond the basic game. For each item, say what it is AND which tools / libraries / techniques you used to build it.>

- <Feature 1 — what it is; tools/techniques used>
- <Feature 2 — what it is; tools/techniques used>

## Tools and Libraries Used

- <e.g., Raylib (graphics, sound, input), the C standard library, ...>

## Use of Generative AI  (required)

<Disclose any use of AI tools. Which parts of the code were AI-assisted, and how you checked and understood the output. Remember: you must be able to explain every part of your code — including AI-assisted parts — in your 5-minute walkthrough video.>

## Notes

<Anything else you want the TAs to know.>
