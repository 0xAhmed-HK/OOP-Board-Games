 
# CS213 - OOP Board Games (GUI)

Student group project built with C++17 and Win32 (`GUI_All_Games.cpp`).

## How to Compile and Run (Windows)
Open Command Prompt or PowerShell in the project folder and run:

```bash
g++ -std=c++17 -O2 -mwindows GUI_All_Games.cpp XO_Game.cpp Misere_Game.cpp Diamond_Game.cpp FiveByFive_Game.cpp SUS_Game.cpp FourInARow_Game.cpp Word_Game.cpp Game7_4x4.cpp Game8_Pyramid.cpp Numerical_Game.cpp Infinity_Game.cpp Memory_Game.cpp -o BoardGamesGUI.exe -lgdi32 -luser32
```

Then run:

```bash
BoardGamesGUI.exe
```
