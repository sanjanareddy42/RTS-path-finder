# RTS Pathfinder (Backend) - Take-Home Submission

## What this project does
This is a backend-focused C++17 solution for RTS unit pathfinding on a grid battlefield.

Given:
- a map
- one unit start position
- one target position

the program returns a valid movement path from start to target using only 4-direction movement.

The project also includes an optional multi-unit planner for simultaneous movement with collision avoidance.

## Input format support (RiskyLab Tilemap compatible)
The loader supports the required JSON fields:
- `width`
- `height`
- `layers[0].data`

Tile values handled:
- `0` = start
- `8` = target
- `3` = elevated terrain (blocked)
- `-1` = reachable ground

## Tech stack
- Language: C++17
- Build in this environment: `g++` (MSYS2 UCRT64)
- Third-party libraries: none

## Solution architecture
- `GridMap` stores terrain, dimensions, and optional start/target markers.
- `JsonTilemapIO` loads/exports the required map JSON representation.
- `Pathfinder` implements A* (Manhattan heuristic) for shortest 4-neighbor path.
- `MultiUnitPlanner` handles optional multi-unit time-step planning with collision and swap avoidance.
- `main.cpp` exposes a minimal CLI interface for backend usage.

## Repository structure
- `include/` public headers
- `src/` implementation files
- `tests/test_main.cpp` automated test runner
- `samples/` JSON sample map(s)
- `sample_runs/` sample output logs
- `screenshot/` execution screenshots

## Build and run (exact commands verified on this machine)
Run from project root in PowerShell.

### 1) Build main executable
```powershell
New-Item -ItemType Directory -Force -Path build | Out-Null
C:\msys64\ucrt64\bin\g++.exe -std=c++17 -Iinclude src/grid_map.cpp src/json_tilemap_io.cpp src/pathfinder.cpp src/multi_unit_planner.cpp src/main.cpp -o build/rts_pathfinder.exe
```

### 2) Build tests executable
```powershell
C:\msys64\ucrt64\bin\g++.exe -std=c++17 -Iinclude src/grid_map.cpp src/json_tilemap_io.cpp src/pathfinder.cpp src/multi_unit_planner.cpp tests/test_main.cpp -o build/rts_tests.exe
```

### 3) Run tests
```powershell
build\rts_tests.exe
```

Expected result:
`Passed: 5 Failed: 0`

### 4) Run application
Map-defined start/target:
```powershell
build\rts_pathfinder.exe --map samples/map_32x32.json
```

Random start/target (reproducible):
```powershell
build\rts_pathfinder.exe --map samples/map_32x32.json --random-start --random-target --seed 123
```

Export updated map:
```powershell
build\rts_pathfinder.exe --map samples/map_32x32.json --random-start --random-target --seed 123 --export samples/exported_map.json
```

## CLI options
- `--map <path>` required
- `--start <row> <col>` optional
- `--target <row> <col>` optional
- `--random-start` optional
- `--random-target` optional
- `--seed <number>` optional
- `--export <path>` optional

If both CLI and JSON provide start/target, CLI values take priority.

## Testing coverage
Automated tests currently validate:
- path exists in obstacle map
- no-path scenario
- JSON load correctness
- JSON write + read round-trip correctness
- multi-unit collision/swap avoidance behavior

## Sample artifacts included
- Sample map: `samples/map_32x32.json`
- Exported sample: `samples/exported_map.json`
- Sample run logs:
	- `sample_runs/sample_output_1.txt`
	- `sample_runs/sample_output_2.txt`
- Screenshots: `screenshot/`

## Design choices and trade-offs
- A* was selected for good performance and deterministic shortest path behavior on grid maps.
- Manhattan distance is appropriate because movement is only horizontal/vertical.
- Custom lightweight test runner keeps setup simple and dependency-free.
- JSON parser intentionally focuses on required assignment fields for reliability and scope control.

## Clarifications and assumptions documented
- Required RiskyLab-compatible fields are supported exactly as needed for this task.
- Any tile value other than `3` is treated as walkable ground, with `0` and `8` additionally marking start/target.
- The included sample map is 32x32 (assignment minimum requirement).

## Requirement mapping (backend scope)
- Clean modular code structure: completed
- Maintainable/readable implementation: completed
- Efficient and accurate algorithm: completed (A* + tests)
- Backend UI (terminal): completed
- Documentation with build/run/design details: completed
- Sample runs and outputs: completed
- Third-party library documentation: completed (`none`)

## Notes for evaluator
This submission is backend-only by design, matching the assignment guidance that a minimal terminal UI is acceptable for backend roles.

## Feedback on assignment
1. Helpful: clear movement constraints and tile semantics.
2. Challenge: full external JSON schema details were not fully specified.
3. Suggestion: include one canonical JSON sample directly in assignment text.
4. Suggestion: explicitly state whether shortest path optimality is mandatory.
