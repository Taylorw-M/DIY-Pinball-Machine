# ESP32 Digital Pinball

**Embedded Systems · C++ · Real-Time Graphics**

<p align="center"><img src="docs/images/cabinet.jpg" alt="Finished blue wooden pinball cabinet with integrated LCD and arcade controls" width="480"></p>

## Overview

A custom-built digital pinball machine powered by two ESP32 microcontrollers, featuring a real-time physics engine, physical arcade controls, and three sports-themed playfields. The project combines embedded firmware, serial communication, collision simulation, graphics optimization and a handmade enclosure.

## Gameplay demo

[![Watch the hardware gameplay demonstration](docs/images/gameplay-preview.jpg)](docs/media/gameplay.mp4)

[Watch or download the gameplay video (MP4)](docs/media/gameplay.mp4).

## Technical highlights

- Dual-microcontroller architecture separating physical input from game logic and graphics.
- 240 Hz fixed-timestep physics engine.
- Optimized native-orientation RGB graphics rendering with incremental updates.
- UART communication between the ESP32 controllers using encoded button states.
- Persistent high scores and settings.
- Custom-built physical enclosure with two arcade buttons.
- USB serial controls and performance instrumentation for hardware debugging.

## Game boards

![Seahawks, Mariners and Washington State Cougars playfield previews](docs/images/playfields.jpg)

Three themed playfields feature distinct layouts, targets and scoring mechanics. Two physical buttons operate the flippers and provide menu navigation and ball launching. No touchscreen or speaker is required in the finished cabinet.

## System architecture

```mermaid
flowchart LR
    L[Left arcade button] --> F[ESP32 Feather V2]
    R[Right arcade button] --> F
    F -->|UART button mask| C[ESP32-S3 CrowPanel]
    subgraph CPanel[CrowPanel firmware]
        C --> G[Game state and physics]
        G --> D[Native renderer]
        G --> P[Persistent settings]
    end
    D --> LCD[7-inch RGB LCD]
    USB[USB serial test input] --> C
```

The Feather reads the physical controls and sends their state to the CrowPanel. The CrowPanel owns the game simulation, scoring, menu logic, graphics and persistent settings. Both boards share a regulated 5 V supply.

## Performance engineering

The initial renderer redrew and transferred a full 480 × 800 RGB565 sprite every frame. On-device profiling measured **2.8 FPS**, with 283.1 ms of the 359 ms average rendering time spent in sprite transfer. The long blocking frames also prevented the simulation from consistently reaching its intended update rate.

The rendering path was redesigned to use native orientation and avoid unnecessary screen updates. Subsequent idle measurements showed a stable 240 Hz simulation, no dropped simulation time and a maximum main-loop duration of approximately 1.01 ms. Gameplay was visually improved; a comparable active-gameplay benchmark remains to be recorded.

See the [performance case study](docs/performance.md) for measurements, interpretation and a reproducible benchmark plan.

## Technologies

C++ · Arduino framework · PlatformIO · ESP32 / ESP32-S3 · LovyanGFX · UART · GPIO · PSRAM · fixed-timestep simulation

## Documentation

| Document | Contents |
|---|---|
| [System architecture](docs/architecture.md) | Controller responsibilities, protocol, game loop and rendering |
| [Performance engineering](docs/performance.md) | Profiling, bottlenecks, optimization and benchmarks |
| [Hardware](docs/hardware.md) | Components, cabinet and power design |
| [Wiring](docs/wiring.md) | Connections and electrical precautions |
| [Installation](docs/installation.md) | Build, flash, controls and testing |

## Development and credits

This project was developed with AI-assisted coding and iterative testing on physical hardware. The engineering work included cabinet construction, wiring, integration, on-device profiling and validating changes through gameplay.

The sports-themed artwork references existing teams; the project is an unofficial personal build and is not affiliated with or endorsed by those teams. Third-party artwork and software redistribution rights must be reviewed before public release. See [asset and licensing notes](docs/credits.md).
