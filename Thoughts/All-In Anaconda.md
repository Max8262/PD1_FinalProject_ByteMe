# All-In Anaconda: PRD

Updated Dec 15, 2026. This describes the game as it is built.

## 1. Overview

All-In Anaconda is a snake game where the player collects Snake Dollars in rounds and decides at the end of each round whether to keep the money or gamble it on a roulette wheel. The goal is to bank 1,000,000 Snake Dollars, the Debt, in about 30 minutes.

**Story.** Salazar, an emerald boa, went all in at the All-In Anaconda casino and lost to a rival cobra's unbeatable hand. The casino's rules made him pay 1,000,000 Snake Dollars in damages and took everything he owned. Thrown out with one tarnished chip, he slithers back in to win the Debt back.

**Core loop**

1. Collect Snake Dollars. They go into the round's pot, not into the bank.
2. Eat apples. The 20th apple ends the round.
3. At the roulette wheel, Keep the pot or bet it on a colour.
4. Whatever comes out is banked. Banked money counts toward the Debt and can never be lost.
5. The snake goes back to its starting length and the next round begins.
6. Bank 1,000,000 Snake Dollars to clear the Debt and win.

**No fail state.** A run cannot be lost. Crashing into the edge of the map or the snake's own body starts the day over: the round's pot is lost, the snake shrinks back to its starting length and the round's apple count goes back to zero, and the snake restarts from the center with 3 seconds of invincibility.

**Game name key**

| Term | Meaning |
| --- | --- |
| Snake Dollars | The money. Collected on the map, banked at the wheel |
| The Debt | The 1,000,000 target |
| Round | 20 apples, then the roulette wheel |
| The pot | Snake Dollars collected this round and not banked yet |
| Coin value | Multiplier on every Snake Dollar, won on the slot machine. It works at once and is kept for the rest of the game |
| Percentage | The chance, rolled once a second, that a new Snake Dollar appears |
| Jackpot Apple | Opens the slot machine when eaten |

## 2. What is on the map

| Thing | Look | Behavior |
| --- | --- | --- |
| Snake Dollar | Gold `$` | Adds its worth to the pot. Does not grow the snake. Appears by chance (the Percentage), up to 5 on the map. A game starts with 2. |
| Apple | Green `a` | Grows the snake by one and counts toward the round. Each apple eaten in a round also makes the snake 5% faster until the round ends. 3 are always on the map. |
| Jackpot Apple | Red `J` | Opens the slot machine. Each second there is a 1 in 90 chance that one appears (about one every 90 seconds); only one can be on the map at a time. It stays until it is eaten, the round ends or the snake crashes. |
| Boosters | See section 5 | One appears every 4 seconds, up to 4 at once. Each disappears after 12 seconds. |

**What a Snake Dollar is worth**

```latex
\text{coin worth} = 400 \cdot 1.1^{\,k} \cdot v, \qquad k = \lfloor \text{banked} / 100{,}000 \rfloor
```

Here k is the Debt tier (0 to 9) and v is the coin value (1 until the slot machine raises it). A Snake Dollar pays 400 at the start and about 940 in the last tier.

## 3. Rounds and the roulette wheel

A round lasts until the player has eaten 20 apples. The player controls how long that takes: collecting more Snake Dollars before the 20th apple makes a bigger pot, but also puts more at risk.

When the round ends, the game pauses on the roulette screen. It shows the round number, the pot, a casino wheel with 37 pockets (18 red, 18 black, one green 0), and four choices:

| Choice | Chance | Result |
| --- | --- | --- |
| Keep | Certain | The pot is banked as it is |
| Red | 18 in 37 | The pot is banked ×2 |
| Black | 18 in 37 | The pot is banked ×2 |
| Green 0 | 1 in 37 | The pot is banked ×45 |

A lost bet banks nothing: the pot is gone. Banked money is never at stake.

Red and Black pay ×2, the same as a real casino, so on average a bet on them loses a little (it returns about 97% of the pot). Green pays ×45, more than a real casino's ×36, so on average it returns about 122%.

## 4. Jackpot Apple and the slot machine

Eating a Jackpot Apple pauses the game on the slot machine screen. The player picks what to spin for, then three reels stop one by one. Every spin helps; matching reels help more.

| Reels | Coin value | Percentage |
| --- | --- | --- |
| No match | ×1.3 | +3 |
| Pair | ×1.6 | +6 |
| Three of a kind | ×2 | +9 |

- **Coin value** multiplies every Snake Dollar collected from then on, for the rest of the game. Boosts multiply each other: x1.3 and x1.3 give x1.69.
- **Percentage** starts at 15 and can rise to 100. It lasts for the rest of the run.

## 5. Boosters

| Booster | Original name | Type | Effect |
| --- | --- | --- | --- |
| Hot Streak / Cold Feet | Speed Up / Down | Neutral | The snake moves faster or slower for 6 seconds. |
| Crooked Dealer | Reverse Control | Negative | Controls are flipped for 6 seconds: S / D / W / A move the snake up / left / down / right. |
| Double Cross | Head Inversion | Neutral | Head and tail swap. The new head faces the way the old tail was pointing away from. |
| Tarnished Chip | Protection | Positive | For 15 seconds, one crash costs nothing. |
| Back Door | Portal | Neutral | A pair of portals placed far apart. Entering one moves the head to the other. |
| Chip Magnet | Magnets | Positive | For 8 seconds, Snake Dollars near any part of the snake are collected. |

## 6. Map system

Players build their own table (map) in the Map Maker in three ways.

| Method | Behavior |
| --- | --- |
| Free draw | Left mouse draws floor, right mouse erases, on an open canvas. |
| Preset shape | One button cycles through rectangle, ellipse, diamond, cross and ring. |
| N × M grid | Type two numbers from 5 to 40 to get an N × M grid. |

A map can be played when it has at least 20 floor cells in one connected piece. Items never appear in dead ends, where a snake could not turn around.

## 7. Screens

| Screen | What it does |
| --- | --- |
| Main menu | Freeplay, Map Maker, Quit. |
| How to play | Shown before a game: the goal, the items and the controls. |
| Game | The board on the left; a side panel with the Debt, the round, what a coin pays, and active effects. |
| Roulette | End of every round (section 3). |
| Slot machine | After a Jackpot Apple (section 4). |

## 8. Pacing

The numbers come from a bot that plays the real game rules (`make playtest`). They are starting values, not final.

| Measure | Value |
| --- | --- |
| Bot, median time to clear the Debt | 20.8 minutes |
| Bot, fastest and slowest 10% of runs | 14.1 and 27.8 minutes |
| Bot, Snake Dollars eaten per second | 0.48 |
| Bot, wheel bets per run | about 11 |
| Estimated average player (0.30 Snake Dollars per second) | about 30 minutes |

Run length moves opposite to what a Snake Dollar pays. Raising the starting worth from 400 shortens the run; lowering it lengthens the run.

## 9. Removed from earlier versions

- The Coin Value ladder and the Safe Bet / High Roller / All-In bet menu. Replaced by rounds, the roulette wheel and the slot machine.
- VIP Points.
- Low-risk and high-risk Chance Apples.
- Hunger, the blocks that appeared when the snake went hungry, and molting with its cloudy-eye period.
- Dynamic map events (sudden transformation, rotation, scaling).
- Comp mode (Showdown) and Parkour (The Dirt).

## 10. Open questions

- [ ] **Real play time.** The 30-minute figure for a person is an estimate from the bot. Measure it with real players and adjust what a Snake Dollar pays.
- [ ] **Crash cost.** Losing the whole pot may be too harsh; real players crash far more often than the bot.
- [ ] **Round length.** 20 apples takes the bot about a minute. A shorter round shows the wheel more often.
- [ ] **Number font.** Numbers use the game's pixel font. A cleaner font needs a font file added to the project.
