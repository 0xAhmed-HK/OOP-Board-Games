# FCAI CS213 - OOP Board Games Suite (GUI)

## Compile and Run (Windows / MinGW `g++`)
Open Command Prompt / PowerShell inside the project folder and run:

```bash
g++ -std=c++17 -O2 -mwindows GUI_All_Games.cpp XO_Game.cpp Misere_Game.cpp Diamond_Game.cpp FiveByFive_Game.cpp SUS_Game.cpp FourInARow_Game.cpp Word_Game.cpp Game7_4x4.cpp Game8_Pyramid.cpp Numerical_Game.cpp Infinity_Game.cpp Memory_Game.cpp -o BoardGamesGUI.exe -lgdi32 -luser32
```

Then run the executable:

```bash
BoardGamesGUI.exe
```

## Notes
* Make sure all `.h` and `.cpp` game files and `GUI_All_Games.cpp` are in the same folder.
* Keep `dic.txt` / `dict.txt` in the project folder if Word Tic-Tac-Toe needs word lookups.
