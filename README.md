# GameplayBehaviorMonitor
[![Tests](https://github.com/KyeLib/Gameplay-Behavior-Monitor/actions/workflows/tests.yml/badge.svg?branch=working)](https://github.com/KyeLib/Gameplay-Behavior-Monitor/actions/workflows/tests.yml)

A C++ project for analyzing in-game telemetry and detecting player behavior.

## Overview
This project explores how anti-cheat and integrity monitoring systems can detect suspicious behavior by analyzing gameplay data such as input rate, 
movement patterns, and score changes.

This project focuses on the detection logic itself using simulated or recorded data.

## What it detects
| Check | Catches | Default limit |
| --- | --- | --- |
| Input rate | Auto-clickers, macros | 20 inputs in one second |
| Movement speed | Speed hacks, teleports | 10 meters per second |
| Score gain | Edited scores | 500 points per second |
| Process blacklist | Known cheat programs, by name | `Blacklist.txt` |

The limits are in `DetectionLimits` in `Detection.h`.

## Running it
1. Open `Gameplay-Behavior-Monitor.sln` in Visual Studio 2022
2. Press Ctrl+F5

It analyzes `SampleTelemetry.csv`, which is simulated data with one normal player and three cheaters.
To analyze another recording, pass its path: `Gameplay-Behavior-Monitor.exe recording.csv`

Telemetry columns are `player,time_ms,x,y,inputs,score`. `inputs` is the number of presses since that player's previous sample, and `score` is the running total.

Results go to the console, color coded, and to `monitor.log`. The log starts a new file at 1 MB and keeps 3 old ones.
It includes this PC's hardware GUID and MAC addresses, so check it before sharing it. Git ignores it.

## Running the tests
In Visual Studio, open Test > Test Explorer and press Run All. GitHub also runs them on every push.

## Goals
- [x] Design a C++ system for gameplay data analysis
- [x] Implement detection techniques
- [x] Log violations for later review

## Planned Features (In no specific order)
- [x] Capable of multithreading
- [x] Add thread id
- [x] Implement a max log file size and rotation
- [x] Console output with color coded logs
- [x] Measure timing
- [x] Process list with ids
- [ ] Record memory addresses
- [x] Blacklist processes by name
