# Gantic
[![Tests](https://github.com/KyeLib/gantic/actions/workflows/tests.yml/badge.svg)](https://github.com/KyeLib/gantic/actions/workflows/tests.yml)

Gantic is an educational C++ project inspired by anti-cheat systems.  
It analyzes recorded gameplay to detect common cheats. It also monitors the system by logging events, detecting blacklisted applications, and collecting hardware identifiers for ban use cases.

## Features

- **Gameplay Analysis**
  - Reads simulated or recorded gameplay from a CSV file
  - Checks several players at once using multiple threads
  - Default limits are in `DetectionLimits` in `Detection.h`

  | Check | Catches | Default limit |
  | --- | --- | --- |
  | Input rate | Auto-clickers, macros | 20 inputs in one second |
  | Movement speed | Speed hacks, teleports | 10 meters per second |
  | Score gain | Edited scores | 500 points per second |

- **Structured Logger**
  - Multiple log levels: Info, Warn, Error, Detected
  - Timestamped entries with thread ids
  - Color coded console output
  - Log file starts over at 1 MB and keeps 3 old files
- **Process Enumeration**
  - Lists all running processes with names and process IDs
- **Process Blacklisting**
  - Configurable blacklist (by process name) via .txt file
  - Automatic detection and logging when blacklisted processes are found
- **Hardware Identification (HWID Components)**
  - Windows hardware profile GUID
  - Network interface MAC addresses
  - Designed for hardware-based correlation or ban enforcement

## Running It

1. Open `Gameplay-Behavior-Monitor.sln` in Visual Studio 2022
2. Press Ctrl+F5

It analyzes `SampleTelemetry.csv`, which is simulated data with one normal player and three cheaters.
To analyze another recording, pass its path: `Gameplay-Behavior-Monitor.exe recording.csv`

The CSV columns are `player,time_ms,x,y,inputs,score`. `inputs` is the number of presses since that player's previous sample, and `score` is the running total.

Results go to the console and to `monitor.log`. The log contains your PC's hardware identifiers, so check it before sharing it. Git ignores it.

## Running the Tests

In Visual Studio, open Test > Test Explorer and press Run All. GitHub also runs them on every push.

## Planned Features (In no particular order)

- Heartbeat system
- In-game screenshot capture
- Anti-DLL injection detection
- Detecting automated input by how evenly timed it is
- Reaction time analysis to identify non-human responses
- Memory scanning to detect memory reads and writes

## Example Log Output

The hardware identifiers below are made up.

```
----- Logger initialized -----
[2026-12-12 21:14:33] [thread 193336] [INFO] Profile Guid = {00000000-1111-2222-3333-444444444444}
[2026-12-12 21:14:33] [thread 193336] [INFO] MAC Address: 02-00-00-00-00-01
[2026-12-12 21:14:33] [thread 185820] [INFO] normal_player: no violations in 51 samples
[2026-12-12 21:14:33] [thread 192328] [DETECTED] speed_hacker: Movement speed (m/s) peaked at 40.0, limit 10.0 (2000-3000 ms)
[2026-12-12 21:14:33] [thread 193336] [DETECTED] Blacklisted process detected: cheatengine.exe (PID: 43223)
----- Logger Ended -----
```

## License

This project is provided as-is for educational and personal use.

## Contributing

Contributions, suggestions, and discussions are welcome.
Please open an issue or submit a pull request.

## Acknowledgments

- https://cppreference.com/
- https://www.learncpp.com/
- Microsoft Windows API Documentation
