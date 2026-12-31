# System architecture

[Back to README](../README.md)

## Design overview

The cabinet uses two microcontrollers with separate responsibilities. The Adafruit ESP32 Feather V2 interfaces with two mechanical arcade buttons. The ELECROW CrowPanel integrates an ESP32-S3 and an 800 × 480 RGB LCD operated in portrait orientation. It runs the game engine and renders the playfield. The finished hardware has no speaker.

```mermaid
flowchart TD
    subgraph Input[Physical input]
        L[Left button GPIO 12]
        R[Right button GPIO 27]
    end
    subgraph Feather[ESP32 Feather V2]
        L --> Poll[Active-low input and debounce]
        R --> Poll
        Poll --> Mask[Two-bit state encoder]
        Mask --> TX[UART transmitter]
    end
    subgraph CrowPanel[ESP32-S3 CrowPanel]
        RX[Serial receiver] --> InputState[Input state and press handling]
        Debug[USB serial test commands] --> InputState
        InputState --> Menu[Menu and board selection]
        InputState --> Physics[Fixed-step physics: 240 Hz target]
        Menu --> State[Game state]
        Physics --> State
        State --> Storage[Persistent scores and settings]
        State --> Renderer[Native incremental renderer]
        Renderer --> LCD[RGB display]
        Physics -.-> Stats[Performance diagnostics]
        Renderer -.-> Stats
    end
    TX -->|115200 baud, newline messages| RX
```

This is a logical component diagram, not a claim that the modules run as independent FreeRTOS tasks. The final optimized implementation was not supplied for inspection; task ownership, synchronization and exact framebuffer operations should be checked against that revision.

## Input controller

The documented Feather implementation configures the buttons as active-low inputs with internal pull-ups. A normally open switch connects each GPIO to ground when pressed. The earlier V11 firmware applies a 5 ms debounce and transmits on state changes or every 20 ms. Confirm those intervals in the final firmware before treating them as final specifications.

## UART protocol

The documented protocol is newline-delimited ASCII at 115200 baud (8N1). Each `B,n` message contains a two-bit button state, allowing both inputs to be transmitted together.

| Message | Binary | Meaning |
|---|---|---|
| `B,0` | `00` | Both released |
| `B,1` | `01` | Left pressed |
| `B,2` | `10` | Right pressed |
| `B,3` | `11` | Both pressed |

```mermaid
sequenceDiagram
    participant F as Feather
    participant C as CrowPanel
    F->>C: B,1 (left pressed)
    F->>C: B,3 (both pressed)
    F->>C: B,2 (left released)
    F->>C: B,0 (both released)
```

The earlier receiver validates the message format, accumulates new press edges and clears the button mask if no valid message arrives for 250 ms. These safeguards prevent malformed input and reduce stuck-button behavior when the link is interrupted. The legacy protocol also includes return event messages; audio is not installed in the final cabinet.

## Game simulation and state

The shared C++ engine separates game rules from hardware input and display output. It tracks ball position and velocity, gravity, flippers, collision geometry, target activation, score and remaining balls. The intended fixed timestep is 1/240 s, approximately 4.17 ms. Rendering need not occur on every simulation update: a 30 FPS renderer would display one frame for every eight physics updates.

```mermaid
stateDiagram-v2
    [*] --> Menu
    Menu --> BoardSelection: Both buttons
    BoardSelection --> BoardSelection: Left or right
    BoardSelection --> Ready: Confirm board
    Ready --> Playing: Launch
    Playing --> Ready: Ball lost, lives remain
    Playing --> GameOver: No lives remain
    Playing --> BoardSelection: Hold both
    Ready --> BoardSelection: Hold both
    GameOver --> BoardSelection: Both buttons
```

The diagram simplifies primary gameplay transitions; pause and settings behavior can vary by firmware revision. Board selection is handled separately from normal flipper input so that simultaneous flipper presses can remain useful during play.

## Rendering architecture

The original renderer generated a full portrait sprite in PSRAM and pushed it to the LCD on each frame. The optimized firmware reports a native rendering path and region-based update metrics. The design goal is to retain unchanged pixels, update moving objects and UI only where needed, and avoid repeated full-screen rotated transfers. See [performance engineering](performance.md) for the measured bottleneck and limitations of the available results.

## Persistence and development

The earlier CrowPanel source uses Arduino `Preferences` for selected board, gravity and per-board best scores. The shared engine also has a browser/WebAssembly preview and native C++ tests in the earlier project layout; check that these remain present and compatible with the final repository. USB serial controls allow the LCD firmware to be exercised independently of the Feather.

## Source layout

| Path | Purpose |
|---|---|
| `feather/` | Input controller firmware |
| `crowpanel/` | Display firmware, renderer and platform configuration |
| `shared/` | Shared game rules, simulation and input menu logic |
| `preview/` | Browser preview, if retained |
| `tests/` | Engine regression tests, if retained |

For physical connections, see [wiring](wiring.md).
