# Performance engineering

[Back to README](../README.md)

## Initial problem

The first working hardware version exhibited slow-motion gameplay. Increasing the maximum physics catch-up interval from 50 ms to 250 ms improved game speed but made the low rendering rate more obvious: the ball jumped between widely separated positions. The issue persisted without the UART connection, directing investigation toward the CrowPanel renderer.

## Instrumentation and baseline

Timing was added around simulation, drawing and sprite transfer. The following report was captured during gameplay:

```text
PERF fps=2.8 draw=75.9ms push=283.1ms physics=0.3ms/s steps/s=166.4 target=240.0 maxLoop=359.6ms dropped=332.0ms
```

| Metric | Baseline gameplay |
|---|---:|
| Render rate | 2.8 FPS |
| Draw time | 75.9 ms/frame |
| Transfer time | 283.1 ms/frame |
| Total render time | 359.0 ms/frame |
| Physics frequency | 166.4 Hz |
| Intended frequency | 240 Hz |
| Maximum loop duration | 359.6 ms |
| Dropped time in report window | 332.0 ms |

```mermaid
pie showData
    title Baseline render time (ms)
    "Graphics drawing" : 75.9
    "Sprite transfer" : 283.1
```

Sprite transfer accounted for approximately 78.9% of measured rendering time. At RGB565, the complete 480 × 800 sprite contains 768,000 bytes (750 KiB). The original code allocated this in PSRAM and used `frame.pushSprite(0, 0)` with the LCD rotated to portrait orientation. The measurements establish the transfer as the bottleneck; they do not independently establish how much of that cost arose from software rotation, memory bandwidth, conversion or library internals.

## Optimization approach

```mermaid
flowchart TD
    subgraph Before[Original pipeline]
        A[Draw entire portrait sprite] --> B[Transfer entire sprite] --> C[Display frame]
    end
    subgraph After[Optimized design]
        D[Read game state] --> E[Determine affected regions] --> F[Native rendering path] --> G[Update display regions]
    end
```

The optimization effort focused on avoiding full-screen rotated sprite transfers and unnecessary redraws, retaining a fixed simulation timestep and expanding diagnostics. Native orientation and incremental updates are reflected in the reported metrics; exact dirty-region algorithms and cache structures should be confirmed from the final renderer source. The working display configuration previously required a 12 MHz pixel clock after issues at 24 MHz; the final clock was not independently checked.

## Post-optimization measurements

The following report was captured after optimization while no new frames were being produced:

```text
PERF fps=0.0 draw=0.00ms push=0.00ms physics=0.49ms/s steps/s=240.0 target=240.0 maxLoop=1.01ms dropped=0.00ms internal=342664 psram=6081799 bytes/frame=0 rects/frame=0.0 maxFrame=0.00ms maxAge=0.00ms rebuilds=0 soundDrops=0 path=native
```

| Metric | Original gameplay | Optimized idle |
|---|---:|---:|
| Physics frequency | 166.4 Hz | 240.0 Hz |
| Maximum loop duration | 359.6 ms | 1.01 ms |
| Dropped time | 332.0 ms | 0.00 ms |
| FPS | 2.8 | 0.0 (no new frames) |
| Available internal heap | Not recorded | 342,664 bytes |
| Available PSRAM | Not recorded | 6,081,799 bytes |

These are different workloads, not a controlled speedup comparison. The idle result establishes that the simulation reached its target frequency and the renderer avoided unnecessary updates in that sample. Gameplay was reported visually improved, but a final active frame rate has not been measured in the supplied records.

## Reproducible benchmark plan

1. Record firmware revision, selected board, gravity setting, power source and serial settings.
2. Run each board for at least 30 seconds of active gameplay, including flipper presses and collisions.
3. Capture raw `PERF` lines, excluding menu and idle intervals from active-gameplay statistics.
4. Report median FPS, draw and push times, worst frame duration, simulation frequency, dropped time and bytes/regions updated per frame.
5. Repeat with identical conditions for the old renderer if available. Report differences only for comparable workloads.

Targets: 20 FPS minimum, 30 FPS preferred, approximately 240 simulation updates per second and negligible dropped simulation time. These are goals, not claimed final results.

## Engineering lessons

Profiling identified a memory/display-transfer bottleneck that would not have been solved by optimizing collision arithmetic alone. Fixed-step simulation improves consistency, but it still needs protection from long blocking operations. Avoiding unnecessary work is especially valuable on memory-constrained embedded graphics systems.
