# 🚢 Battleship Game in C

A complete implementation of the classic Battleship game written in **C**, featuring a graphical interface using **SDL3** and multiple gameplay modes.

---

# 📋 Description

This project is a full implementation of the classic **Battleship game** with several gameplay features designed to simulate a real strategic naval battle.

The game includes:

* A graphical interface built with **SDL3**
* Multiple difficulty levels of **Artificial Intelligence**
* **Player vs Player** local mode
* **Manual or automatic ship placement**
* A scoring system to track performance

The objective is simple: **destroy all enemy ships before yours are destroyed.**

---

# ✨ Features

## 🎮 Game Modes

* 🎮 **Player vs Player** (local turn-based mode)
* 🤖 **Player vs AI – Easy** (random shooting)
* 🧠 **Player vs AI – Medium** (targets nearby cells after a hit)
* 🎯 **Player vs AI – Hard** (optimized directional search)

---

## 🎨 Graphics

* Detailed ship models with visual elements
* Smooth gameplay animations
* Visual feedback for hits and misses
* Clear grid-based interface for gameplay

---

## 🧮 Scoring System

| Action      | Points |
| ----------- | ------ |
| Hit a ship  | +10    |
| Sink a ship | +20    |
| Missed shot | -1     |
| Victory     | +100   |
| Defeat      | -50    |

---

## 🚢 Ship Types

| Ship    | Size | Quantity |
| ------- | ---- | -------- |
| Small   | 3×1  | 1        |
| Medium  | 4×1  | 2        |
| Large   | 5×1  | 1        |
| Huge    | 6×1  | 1        |
| Special | 5×2  | 1        |

**Total: 6 ships per player**

---

# 🛠️ Technologies

* **Language:** C (C11 standard)
* **Graphics Library:** SDL3
* **Architecture:** Modular project structure
* **Game Logic:** Grid-based algorithms and AI strategies

---

# 📦 Requirements

To run this project you need:

* **C Compiler**

  * GCC
  * Clang
  * MSVC

* **SDL3 Library**

---

# ⚙️ Installing SDL3

## Linux (Ubuntu / Debian)

```bash
sudo apt update
sudo apt install libsdl3-dev
```

## macOS (Homebrew)

```bash
brew install sdl3
```

## Windows (MinGW)

1. Download SDL3 from the official website
2. Extract the files into a folder such as:

```
C:\SDL3
```

3. Configure environment variables if necessary.

---

# 🚀 Installation

## Clone the repository

```bash
git clone https://github.com/YOUR-USERNAME/battleship-c.git
cd battleship-c
```

---

# 🧑‍💻 Compilation

## Linux / macOS

```bash
gcc src/*.c -o battleship -I./include -lSDL3 -lm
```

## Windows (MinGW)

```bash
gcc src/*.c -o battleship.exe -I./include -IC:\SDL3\include -LC:\SDL3\lib -lmingw32 -lSDL3main -lSDL3
```

---

# 🎮 How to Play

## Start the Game

Run the executable:

```bash
./battleship
```

Then:

1. Choose the game mode
2. Enter player name(s)
3. Select ship placement
4. Start the battle

---

## Ship Placement

* Manual placement allows you to strategically position ships.
* Ships cannot overlap.
* Ships must stay inside the grid.

---

## Gameplay

* Click on the **enemy grid** to fire a shot.
* Your grid shows your own ships.
* The enemy grid hides the opponent's ships.

---

# 🗺️ Game Legend

| Symbol | Meaning                  |
| ------ | ------------------------ |
| 🟦     | Water (not targeted yet) |
| ⚫      | Missed shot              |
| 🔴     | Hit                      |
| 💀     | Ship destroyed           |

---

# 📁 Project Structure

```
battleship-c
│
├── src
│   ├── main.c
│   ├── game.c
│   ├── ai.c
│
├── include
│   ├── game.h
│   ├── ai.h
│
├── assets
│   ├── textures
│   ├── sounds
│
└── README.md
```

---

# 👨‍💻 Author

**Imad KHALFI **
Engineering Student in **Data Science**

---

# ⭐ Contribution

Contributions are welcome.
If you want to improve the project, feel free to **open an issue or submit a pull request**.

---
