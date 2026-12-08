# All-In Anaconda: Product Requirements Document

A snake game built around custom maps, random boosters, and risk/reward mechanics.

## Contents

1. [Map System](#1-map-system)
2. [Boosters](#2-boosters)
3. [Special Mechanics](#3-special-mechanics)
4. [Game Modes](#4-game-modes)
5. [Open Questions](#5-open-questions)

---

## 1. Map System

### 1.1 Custom Map Maker

Players can create their own map in three ways:

| Method | Description |
|---|---|
| **Free draw** | Draw a custom shape on an open canvas. The UI should be clean and intuitive, with presets available for inspiration. |
| **Random shape** | One button cycles through the existing presets. |
| **N × M grid** | Type two arbitrary numbers (N, M) to get an N × M grid. |

### 1.2 Dynamic Map Events

Players get bored on one map, so the map changes mid-game to shift the tempo and raise difficulty.

| Event | Behavior |
|---|---|
| **Sudden Transformation** | The map suddenly changes into a different shape. |
| **Sudden Rotation / Scaling** | The map rotates clockwise or counterclockwise, or its length is scaled. |

---

## 2. Boosters

Boosters are orbs and objects that appear on the map and add surprise.

| Booster | Type | Status |
|---|---|---|
| Speed Up / Down | Neutral | |
| Reverse Control | Negative | |
| Head Inversion | Neutral | |
| Protection | n/a | |
| Portal | n/a | |
| Fentanyl  | n/a | |
| Magnets | n/a | |
| Apples | n/a | |

### 2.1 Speed Up / Down (Neutral)

Speed orbs temporarily increase or decrease the snake's velocity. Speed strongly affects difficulty and tempo, so this adds an element of surprise.

### 2.2 Reverse Control (Negative)

The reverse orb suddenly inverts the controls. Pressing **S / D / W / A** moves the snake **up / left / down / right** (instead of the usual W / A / S / D). The sudden inversion adds surprise and difficulty.

### 2.3 Head Inversion (Neutral, under consideration) -> Percocet

The snake's head becomes its tail and vice versa. The new head's direction is opposite to the old tail's direction. This can cause a game over if the new head runs straight into the body.

### 2.4 Protection

The snake gains a protective layer for a set time.

- If the snake bites itself or hits a wall while protected, it respawns from the **center of the map**.
- It also gains **3 seconds of immortality**.
- The player restarts **without losing progress**.

### 2.5 Portal

Portals spawn randomly as a pair of icons, separated by at least a minimum **Manhattan distance that scales with snake length**. They can save the snake or trap it in an awkward spot.

### 2.6 Fentanyl 

Fentanyl spawn randomly on the map. They behave like walls. This pushes the player to eat coins quickly.

### 2.7 Magnets

Magnets spawn randomly on the map and act like real magnets. Food within a set **Manhattan distance** of any snake segment is pulled in and absorbed.

### 2.8 Casino Entry

Apples give **random multipliers for the coins or spawn probability for the apples**.

### 2.9 Coins

Coins add a measily one*x point to the goal, players could bet on it to make a coin worth higher.

### Experience Points

Experience Points would randomly spawn on the map. Users could pick it up and level up their odds.

---

## 3. Special Mechanics

These are original Traditional Chinese specs, translated here with the original names kept.

### 3.1 Brief Invincibility (短暫無敵模式)

A short invincible state in which touching the snake's own body does not cause death.

### 3.2 High-Risk Sacrifice (高風險犧牲)

The player stakes **snake length as chips** in exchange for a better jackpot payout.

### 3.3 Molting & Cloudy-Eye Period (脫皮及濁眼期)

| Phase | Description |
|---|---|
| **Molt (脫皮)** | The player can trigger molting, or it can be triggered on them. |
| **Cloudy-eye period (濁眼期)** | After molting, the player can only see the map around the snake's head. Duration is **positively correlated with level / score**. |
| **Molt benefits** | Short-term immunity to mines (地雷), **or** a better reward from the next apple. |

---

## 4. Game Modes

### 4.1 Comp Mode

- **Players:** Player vs Bot.
- **Map:** Cut along the **diagonal into two halves**. Each half contains only complete grid cells.
- **Reward choice:** When a player eats a reward on their own half, they choose one of two options:
  1. **Expand** their own map, or
  2. **Put it into the jackpot** and gamble.

### 4.2 Freeplay

Freeplay uses **Chance Apples**, which draw a random outcome when eaten.

| Apple type | Outcome pool |
|---|---|
| **Low-risk** | A random, fairly ordinary reward. |
| **High-risk** | A random better reward **or** a slightly worse penalty. |

| Outcome tier | Effects |
|---|---|
| **Ordinary rewards** | Growth multiplier draw; short-term growth speed draw |
| **Better rewards** | Short-term invincibility; Protection(s) |
| **Slightly worse penalties** | Shrink multiplier draw; short-term shrink speed draw |

### 4.3 Parkour

A mode where players practice their movement skills.

---

## 5. Open Questions

Items in the source text that were unclear and need confirming:

1. **Corrupted Blocks trigger.** The source sentence was garbled. I read it as spawning when food is *not* eaten within a set time. Please confirm.
2. **Mines (地雷).** The molt benefit mentions mines, but no mine object is defined anywhere. Is it a new booster, or does it mean the corrupted blocks?
3. **Booster types.** Only Speed (Neutral), Reverse Control (Negative), and Head Inversion (Neutral) are classified. Protection, Portal, Corrupted Blocks, and Magnets still need a type.
4. **Head Inversion.** It is marked "under consideration". Is it in scope for v1?
5. **Chance Apples vs. Apples.** The "Apples" booster (growth multipliers) and Freeplay's Chance Apples overlap. Are they the same item?
6. **High-Risk Sacrifice.** The stake size, the jackpot odds, and where it appears (which modes) are undefined.
7. **Parkour.** There is no spec beyond a one-line description.
