# Wiring guide

[Back to README](../README.md)

## Power distribution

```mermaid
flowchart TD
    PSU[Regulated 5 V / 4 A PSU] --> V[Positive distribution connector]
    PSU --> G[Ground distribution connector]
    V --> FU[Feather USB power header]
    G --> FG[Feather GND]
    V --> CV[CrowPanel USB-C VBUS]
    G --> CG[CrowPanel USB-C GND]
```

Power branches are connected in parallel. The USB-C power cable and UART harness serve different purposes. The installed cabinet has no speaker.

## Button wiring

| Component terminal | Feather connection |
|---|---|
| Left button NO | GPIO 12 |
| Right button NO | GPIO 27 |
| Both COM terminals | GND |

Inputs use internal pull-ups, so a pressed button reads LOW. GPIO 12 is a boot-strapping pin on the ESP32; verify reliable startup with the actual switch configuration.

## UART wiring

The following signal assignments are from the earlier V11 firmware and must be checked against the final code, actual harness and display board revision before use.

| Feather | CrowPanel | Direction |
|---|---|---|
| GPIO 13 (TX) | UART0 RX | Feather to display |
| GPIO 25 (RX) | UART0 TX | Display to Feather (legacy return path) |
| GND | GND | Common reference |
| Not connected | UART power conductor | Leave isolated |

The successful hardware test established button communication. The harness colors alone do not verify signal direction. UART0 may share the display's programming interface; check the schematic for bridge contention before duplicating the connection. Use only compatible 3.3 V logic signals.

## Electrical precautions

- Disconnect the supply before changing wiring; keep bare conductors insulated and mechanically secured.
- Verify supply polarity and voltage with a multimeter before connecting either board.
- Use a USB-C supply connection rated for the display's current requirement. Do not rely on conductor colors alone or assume any arbitrary USB cable is suitable.
- Do not feed 5 V into GPIO, 3V or BAT pins.
- Disconnect external power from a controller and isolate UART wiring before connecting its computer USB cable for programming; avoid backfeeding or driving the shared UART interface from two sources.
- Verify the actual display connector pinout and final firmware assignments before reproducing this wiring.
