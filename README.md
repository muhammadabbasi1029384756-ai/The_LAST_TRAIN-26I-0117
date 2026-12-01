# The Last Train - Programming Fundamentals Project (Procedural / No Structs)

CS-1002: Programming Fundamentals (AI & DS)

## Architecture Overview
This project strictly follows primitive procedural programming concepts:
- **No Structs / No OOP**: All variables, game statuses, inventory, and building rooms are stored in primitive types (`int`, `char`, `bool`) and multi-dimensional parallel arrays.
- `include/`: Modular C++ header definitions (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`).
- `src/core/`: Modular implementation files.
- `data/`: Building map (`building.txt`) and configuration (`initial-state.txt`).
- `out/`: Runtime save states (`savegame.txt`) and session summary reports (`game_summary.txt`).
- `docs/`: Architecture diagram (`Project_Diagram.jpg`), program flowchart (`Flowchart.png`) and console screenshot (`ConsoleUI.png`).
- `TheLastTrain-26I-0117.pptx`: project presentation.

## Build Instructions (g++ C++17)
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```
or with CMake:
```bash
cmake -S . -B build && cmake --build build
```

## Running the Simulation
1. Run from the project root so the relative paths `./data/` and `./out/` resolve:
   ```bash
   ./last_train
   ```
2. At launch, choose a starting room as `<floor> <room>` (e.g. `4 2`). The room is checked with `validateStartingRoom()`, which confirms the Train Boarding Platform (F5-R2) is reachable from it.
3. Each turn shows the building map (same layout as Figure 1 of the project brief: staircases on the left, Lift 1 between R2 and R3 on floors 1-2, Lift 2 on the right), a legend of passages and item symbols, and the status dashboard.
4. Type `help` in game for the command list (`move`, `inspect`, `collect`, `use`, `unlock`, `objectives`, `save`, `load`, `quit`).
5. `./out/` is created automatically if it is missing. `save` writes `./out/savegame.txt`; the game always writes `./out/game_summary.txt` when it ends (victory, defeat, quit or end of input).

## Verifying Deterministic Output
The `data/` folder contains scripted input files. Run the same script twice and compare the outputs:
```bash
./last_train < data/test-full-route.txt > run1.txt && cp out/game_summary.txt summary1.txt
./last_train < data/test-full-route.txt > run2.txt && cp out/game_summary.txt summary2.txt
diff run1.txt run2.txt && diff summary1.txt summary2.txt && echo "Deterministic"
```
`data/test-invalid-inputs.txt` covers rejected actions (bad moves, locked door, missing items, unknown commands) plus save/load.
`data/test-full-route.txt` starts in F4-R2 and completes every objective: VICTORY with 520 / 520, Energy 7 and Time 2 left. F4-R2 is the only start room from which the full mission fits inside the 50 Time budget.
`out/` contains the committed sample run produced by `data/test-full-route.txt`.

## Output File Formats
* `out/savegame.txt` is split into `[PLAYER]`, `[INVENTORY]`, `[OBJECTIVES]` and `[ROOMS]` sections of `KEY = VALUE` lines (lines starting with `#` are comments). Objectives are stored by name as `YES`/`NO`, and each room lists its remaining item symbols. `load` reads the file into temporary arrays first, so a missing or broken save is rejected without changing the current game.
* `out/game_summary.txt` is a boxed report: outcome and reason, Score/Energy/Time bars, an objective table with room, status and points earned (missed points shown in brackets) plus the total, and a session audit of commands issued, accepted and rejected.

## Rules Summary
* Energy and Time are clamped to 0..100 (start: Energy 100, Time 50, Score 0). If either reaches 0, the mission fails.
* Costs: door/stairs -2E/-1T, window -3E/-2T, lift -4E/-3T, inspect -1E/-1T, pickup -1E/-1T, item use or cabinet unlock -1E/-1T. Rejected actions cost nothing.
* Two Energy Packs (+25 Energy each) in F1-R4, Emergency Toolkit +15 Energy, Observation Token +15 Time.
* Lift 2 runs normally only once the Fuse is installed in F3-R4 and the Lift Pass is collected (in either order). Before that, the Emergency Access Card gives 3 emergency trips.
* Maximum score: 520.
