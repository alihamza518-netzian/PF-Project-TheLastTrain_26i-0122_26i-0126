# The Last Train

## Build and run

Open PowerShell in the project folder and compile the game with:

```powershell
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train.exe
```

Run it from the project folder so the relative data and output paths work:

```powershell
.\last_train.exe
```

Press Enter at the opening screen. Follow the menu prompts to play; type `help` for the in-game instructions.

## Game files

- `data/building.txt` contains the building map and room contents.
- `data/initial-state.txt` contains the starting resources and objectives.
- `out/savegame.txt` stores the game state when option 7 is selected.
- `out/game_summary.txt` records the result and final score, resources, and objectives when a session ends.

## Check repeatable output

The game should produce the same output files when started from the same data and given the same choices.

1. Run the game, press Enter, then choose `0` to end the session.
2. Check the summary file's SHA-256 hash:

   ```powershell
   Get-FileHash out/game_summary.txt -Algorithm SHA256
   ```

3. Run the game again and make the same choices. Check the hash again. It should match the first run.
4. To check saved game data, run the game from its initial state, press Enter, choose `7`, and record the hash:

   ```powershell
   Get-FileHash out/savegame.txt -Algorithm SHA256
   ```

5. Repeat the same save sequence from the same initial files. The save file's hash should match.
