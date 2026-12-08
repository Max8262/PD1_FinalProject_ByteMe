# All-In Anaconda: PRD

Dec 8, 2026

## 1. Overview

All-In Anaconda is a classic snake game where the player eats Snake Dollars for points and gambles to raise what each coin is worth. The goal is to reach 1,000,000 Snake Dollars, the Debt, in about 20 to 25 minutes.

**Story.** Salazar, an emerald boa, went all in at the All-In Anaconda casino and lost to a rival cobra's unbeatable hand. The casino's rules made him pay 1,000,000 Snake Dollars in damages and took everything he owned. Thrown out with one tarnished chip, he slithers back in to win the Debt back.

**Core loop**

1. Eat Snake Dollars. Each one scores its base worth times the current Coin Value.
2. Eat a Jackpot Apple to Place a Bet.
3. A win moves Coin Value up the ladder, and a Bad Beat moves it down.
4. Reach 1,000,000 Snake Dollars to clear the Debt and win.

**Fail state.** Standard snake rules apply. Hitting a wall, a Bouncer or your own body ends the run unless a Tarnished Chip or Ace in the Coil is active.

**Game name key**

| Term | Meaning |
| --- | --- |
| Snake Dollars | Points and coins |
| The Debt | The 1,000,000 target score |
| Coin Value | Multiplier on every coin, set by betting |
| Jackpot Apple | Triggers a bet when eaten |

## 2. Pacing and balance targets

An average player clears the Debt in a median 22.1 minutes, and 80% of runs finish between 15.6 and 30.3 minutes. These numbers come from a Monte Carlo model of 1,500 to 3,000 runs per row. They are starting values for playtesting, not final.

Every coin scores its base worth for the current Debt tier, times the Coin Value rung:

```latex
\text{coin worth} = b_0 \cdot g^{\,k} \cdot R, \qquad b_0 = 500,\; g = 1.1,\; k = \lfloor \text{score} / 100{,}000 \rfloor,\; R \in \{1, 1.5, 2, 3, 5, 8\}
```

Here k is the Debt tier (0 to 9) and R is the current rung of the Coin Value ladder.

**Model assumptions**

- Average player eats 0.30 coins per second, with a skill spread of plus or minus 15% across players.
- A Jackpot Apple is eaten about every 30 seconds (between 18 and 42), giving about 44 bets per run.
- Bet choices in the baseline mix are 60% Safe, 30% High Roller, 10% All-In.
- Coin Value starts at rung 1 (×1) every run.

**Pacing by Debt tier (average player)**

| Tier | Score range | Base coin worth | Median time at end of tier |
| --- | --- | --- | --- |
| 0 | 0 to 100k | 500 | 5.0 min |
| 1 | 100k to 200k | 550 | 7.6 min |
| 2 | 200k to 300k | 605 | 10.0 min |
| 3 | 300k to 400k | 666 | 12.3 min |
| 4 | 400k to 500k | 732 | 14.3 min |
| 5 | 500k to 600k | 805 | 16.2 min |
| 6 | 600k to 700k | 886 | 18.0 min |
| 7 | 700k to 800k | 974 | 19.4 min |
| 8 | 800k to 900k | 1,072 | 20.9 min |
| 9 | 900k to 1M | 1,179 | 22.3 min |

**Outcomes by strategy and skill**

| Case | p10 | Median | p90 |
| --- | --- | --- | --- |
| Mixed bets, skill spread | 15.9 | 22.5 | 31.1 |
| Always Safe (average skill) | 15.0 | 21.5 | 31.4 |
| Always High Roller (average skill) | 16.1 | 22.2 | 29.5 |
| Always All-In (average skill) | 17.6 | 23.1 | 29.4 |
| Weak player (0.20 coins/s) | 23.9 | 32.2 | 42.1 |
| Average player (0.30 coins/s) | 15.6 | 22.1 | 30.3 |
| Strong player (0.40 coins/s) | 11.8 | 17.1 | 24.4 |
| Never bet (stays at ×1) | n/a | 76.0 | n/a |

Times are in minutes. Two results shape the design:

- Betting is required. Without it, the Debt takes about 76 minutes.
- No bet tier dominates. The three strategy medians sit within 1.6 minutes of each other.

**Tuning levers**

- Run length scales roughly with 1 / b_0. Raising b_0 by 10% shortens the median by about 2 minutes.
- A weak player takes about 32 minutes. If that is too long, add a floor rung that rises with Debt tier, so a bad streak cannot stall a run.

## 3. Gambling system

The player raises Coin Value by betting. Each bet moves the Coin Value up or down a six-rung ladder, so one bad streak cannot wipe out a run and one good streak cannot end it early.

**Coin Value ladder**

| Rung | 1 | 2 | 3 | 4 | 5 | 6 |
| --- | --- | --- | --- | --- | --- | --- |
| Coin Value | ×1 | ×1.5 | ×2 | ×3 | ×5 | ×8 |

Coin Value cannot go below rung 1 or above rung 6. A run starts at rung 1.

**Place a Bet**

Eating a Jackpot Apple opens the bet menu. The player picks one tier.

| Bet tier | Win chance | On win | On loss (Bad Beat) | Extra cost |
| --- | --- | --- | --- | --- |
| Safe Bet | 55% | Up 1 rung | Down 1 rung | None |
| High Roller | 50% | Up 2 rungs | Down 2 rungs | None |
| All-In | 45% | Up 3 rungs | Down 3 rungs | Stakes snake length (see below) |

**All-In**

All-In is the High-Risk Sacrifice mechanic. The player stakes snake length as chips for a better jackpot payout. The balance model counts only the rung moves above, so the length stake and any jackpot bonus are unmodeled. Both need tuning so All-In stays near the other tiers (23.1 min median against 21.5 and 22.2).

**Jackpot Apples**

- Spawn about every 30 seconds, giving about 44 bets in an average run.
- Replace the original Casino Entry apple. Their random multipliers now come from the bet result instead.
- The player must not die while choosing. Proposed default: time slows for 3 seconds, and no input picks Safe Bet.

**Snake Dollars (coins)**

- A coin scores base worth times Coin Value, using the formula in section 2.
- Base worth grows 10% per Debt tier, from 500 up to 1,179.

**VIP Points**

- Spawn randomly on the map.
- Picking one up levels the player's odds up.
- Not yet in the balance model. Suggested use: +2% win chance per level on every tier, capped at +10%.

## 4. Boosters

Boosters are orbs and objects that spawn on the map to add surprise. Types below are proposed, since the source left most of them unclassified.

| Booster | Original name | Type | Effect |
| --- | --- | --- | --- |
| Hot Streak / Cold Feet | Speed Up / Down | Neutral | Temporarily raises or lowers snake speed. Speed strongly affects tempo and difficulty. |
| Crooked Dealer | Reverse Control | Negative | Inverts controls: S / D / W / A move the snake up / left / down / right instead of W / A / S / D. |
| Double Cross | Head Inversion (Percocet) | Neutral | Head and tail swap. The new head faces opposite the old tail's direction. Can end the run if it points into the body. |
| Tarnished Chip | Protection | Positive | Protective layer for a set time. On hitting a wall or its own body, the snake respawns at the map center with 3 seconds of immortality and keeps all progress. |
| Back Door | Portal | Neutral | Spawns as a pair of icons separated by a minimum Manhattan distance that scales with snake length. Can save the snake or trap it. |
| Bouncers | Fentanyl | Negative | Spawn randomly and act as walls. Pushes the player to grab coins quickly. |
| Chip Magnet | Magnets | Positive | Spawns randomly. Food within a set Manhattan distance of any snake segment is pulled in and absorbed. |

The real drug names (Fentanyl, Percocet) are replaced by story names, which avoids store-rating and platform issues.

Jackpot Apples, Snake Dollars and VIP Points are defined in section 3.

## 5. Map system

Players build their own table (map) in three ways, and the table changes mid-game so one map never gets stale.

**Table builder**

| Method | Name | Behavior |
| --- | --- | --- |
| Free draw | Draw the Table | Draw a custom shape on an open canvas. The UI is clean and intuitive, with presets for inspiration. |
| Random shape | Shuffle | One button cycles through the existing presets. |
| N × M grid | Custom Table | Type two numbers (N, M) to get an N × M grid. |

**Dynamic table events**

| Event | Behavior |
| --- | --- |
| House Reshuffle (Sudden Transformation) | The map suddenly changes into a different shape. |
| Roulette Spin (Sudden Rotation) | The map rotates clockwise or counterclockwise. |
| Raise the Stakes (Scaling) | The map's length is scaled. |

## 6. Special mechanics

These specs come from the original Traditional Chinese notes, with the original names kept in brackets.

**Ace in the Coil (Brief Invincibility, 短暫無敵模式)**

A short invincible state in which touching the snake's own body does not cause death.

**All-In (High-Risk Sacrifice, 高風險犧牲)**

Defined in section 3 as the highest-risk bet tier.

**Shed Skin and Blind Bet (Molting and Cloudy-Eye Period, 脫皮及濁眼期)**

| Phase | Name | Description |
| --- | --- | --- |
| Molt (脫皮) | Shed Skin | The player can trigger it, or it can be triggered on them. |
| Cloudy-eye (濁眼期) | Blind Bet | After molting, the player sees only the map around the snake's head. Duration is positively correlated with level and score. |
| Molt benefit | Fresh Skin | Short-term immunity to mines (地雷), or a better reward from the next apple. |

## 7. Game modes

**Casino Floor (Freeplay)**

The main mode, balanced in section 2. The original design also has Chance Apples that draw a random outcome when eaten, in two risk levels:

| Apple | Outcome pool |
| --- | --- |
| Low-risk | A random, fairly ordinary reward. |
| High-risk | A random better reward, or a slightly worse penalty. |

| Outcome tier | Effects |
| --- | --- |
| Small Win | Growth multiplier draw; short-term growth speed draw |
| Big Win | Ace in the Coil; Tarnished Chip |
| Bad Beat | Shrink multiplier draw; short-term shrink speed draw |

How these outcome pools combine with the bet tiers in section 3 is an open question.

**Showdown (Comp Mode)**

- **Players:** the player against the Rival Cobra (the bot).
- **Table:** cut along the diagonal into two halves, each holding only complete grid cells.
- **Reward choice:** when a player eats a reward on their own half, they choose one of two options:
  1. Expand their own table.
  2. Put the reward into The Pot (the jackpot) and gamble.

**The Dirt (Parkour)**

A mode where players practice their movement skills. No spec beyond this line yet.

## 8. Open questions

- [ ] **Showdown win condition.** Is it a race to the Debt, the larger score at a time limit, or something else?
- [ ] **Bet menu.** Does time slow for 3 seconds with Safe Bet as the default, or does the game pause?
- [ ] **All-In stake.** How much length is staked, and what jackpot bonus does a win pay? Neither is in the balance model.
- [ ] **Outcome pools vs. bets.** Do the Casino Floor outcome pools (Small Win, Big Win, Bad Beat effects) apply on top of ladder moves, or replace them?
- [ ] **Mines (地雷).** The molt benefit mentions mines, but no mine object exists. Does it mean Bouncers?
- [ ] **Corrupted Blocks.** The source sentence was garbled. Current reading: Debt Blocks spawn when food is not eaten within a set time. Please confirm.
- [ ] **Double Cross scope.** Head Inversion was marked "under consideration". Is it in v1?
- [ ] **After death.** Does a lost run keep any score, or restart from 0?
- [ ] **The Dirt.** No spec beyond a one-line description.
- [ ] **Playtest inputs.** Confirm the model's 0.30 coins per second and one Jackpot Apple per 30 seconds against real play.
