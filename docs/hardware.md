# Hardware and enclosure

[Back to README](../README.md)

<p align="center"><img src="images/cabinet.jpg" alt="Finished blue wooden cabinet" width="420"></p>

## Components

| Component | Quantity | Role |
|---|---:|---|
| ELECROW CrowPanel 7-inch Basic ESP32-S3 HMI | 1 | Integrated display and game processor |
| Adafruit ESP32 Feather V2 | 1 | Physical button input |
| Normally open arcade buttons | 2 | Flippers and menu controls |
| Regulated 5 V, 4 A DC supply | 1 | Shared power source (20 W rated) |
| Lever connectors and jumper wires | As needed | Power distribution and signals |
| USB-A to USB-C cable, adapted for DC power | 1 | CrowPanel power connection |
| Plywood, fasteners, paint | As needed | Custom cabinet |

The display has an 800 × 480 native resolution and is operated in portrait orientation. The project was developed for an ESP32-S3 configuration with 8 MB PSRAM and 4 MB flash; verify these capacities against the installed board revision before reproducing the build. No speaker is installed. Touch input is not required.

## Cabinet

The wooden enclosure houses the controllers and wiring and provides a mounting surface for the LCD. Arcade buttons are positioned for physical flipper control. The finished cabinet is painted blue, as shown above. The original enclosure plan was approximately 260 × 165 × 124 mm; these were design dimensions, not verified measurements of the finished unit.

See the [playfield previews](images/playfields.jpg) and [gameplay video](media/gameplay.mp4).

## Power

The Feather and display share a regulated 5 V supply through parallel branches and a common ground. The Feather receives power at its USB power header, while the display receives power through its USB-C port. The modified USB cable is a power-only connection; it does not connect the processors for data communication.

See [wiring](wiring.md) for connection details and programming precautions.
