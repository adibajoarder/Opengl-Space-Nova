# 🚀 SkyNova

**SkyNova** is a fast-paced, 2D space shooter game built with **C++** and **OpenGL (GLUT)**. Navigate your rocket through a dangerous meteor field, collect powerful upgrades, and survive as long as you can to achieve the highest score!

---

## 📺 Demo Video

Check out the gameplay in action:

[![SkyNova Demo](https://img.youtube.com/vi/a141y9EabWM/0.jpg)](https://www.youtube.com/watch?v=a141y9EabWM)

---

## ✨ Features

- **Dynamic Gameplay**: Difficulty increases as you level up, with faster and more frequent meteors.
- **Power-Up System**:
  - 🛡️ **SHIELD**: Provides temporary invincibility.
  - 🔫 **TRIPLE**: Shoot three bullets at once for maximum destruction.
  - ⚡ **SPEED**: Increases rocket movement speed and bullet velocity.
- **Visual Effects**:
  - Parallax scrolling star background for a sense of depth.
  - Particle-based explosions when meteors or the rocket are destroyed.
  - Smooth animations and HUD for tracking score, lives, and active power-ups.
- **Audio**: 
  - Background music and sound effects (Beep/PlaySound) for immersive gameplay.

---

## 🕹️ Controls

| Action | Key(s) |
| :--- | :--- |
| **Move Up** | `W` or `↑` |
| **Move Down** | `S` or `↓` |
| **Move Left** | `A` or `←` |
| **Move Right** | `D` or `→` |
| **Shoot** | `SPACE` |
| **Pause/Resume** | `P` |
| **Restart (Game Over)** | `R` |

---

## 🛠️ How to Run

### Prerequisites
1. **Code::Blocks IDE** (or any C++ compiler).
2. **FreeGLUT** library configured in your compiler.
3. **Windows OS** (uses `windows.h` and `mmsystem.h` for sound and timing).

### Setup
1. Clone the repository.
2. Open `SkyNova.cbp` in Code::Blocks.
3. Ensure `music.wav` is present in the project directory for background music.
4. Build and Run (`F9`).

---

## 🏗️ Project Structure
- `main.cpp`: Contains the core game logic, rendering, and input handling.
- `SkyNova.cbp`: Code::Blocks project file.

---

## 📜 License
This project is for educational purposes. Feel free to use and modify!
