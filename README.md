# UNO-in-Raylib

Classic UNO made in C++ with [raylib](https://www.raylib.com/) for the GUI. Playable against 1–3 AI bots using standard UNO rules.

## Build Instructions

The entire game is self-contained in `UNO/main.cpp` with no external asset files required.

### Visual Studio (Windows)

1. Install Visual Studio with the **Desktop development with C++** workload (C++20 support).
2. Open `UNO GUI.slnx`.
3. Restore NuGet packages (**Project → Manage NuGet Packages → Restore**, or right-click the solution → **Restore NuGet Packages**) to download `raylib` (`6.2.0`, listed in `UNO/packages.config`).
4. Select the `x64` platform (`Debug` or `Release`) and build/run (**F5** or **Ctrl+F5**).

> **Note:** `UNO GUI.vcxproj` targets Platform Toolset `v145` (Visual Studio 2026). If you are using an older version such as Visual Studio 2022, retarget the project (e.g., to `v143`) in **Project Properties → General → Platform Toolset**.

### Command Line (`g++`)

With `raylib` installed on your system, compile `UNO/main.cpp` directly using C++20:

**Windows (MinGW / MSYS2):**
```bash
g++ -std=c++20 UNO/main.cpp -o uno.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./uno.exe
```

**Linux:**
```bash
g++ -std=c++20 UNO/main.cpp -o uno -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./uno
```

---

Fundamentals of Computer Programming (FoCP) End Semester Project.

## AI Disclosure

The raylib GUI, buttons, and rendering/drawing code were mostly AI-generated/AI-assisted. The game logic functions, structs, and everything else were completely handwritten.
