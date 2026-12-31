# Installation and testing

[Back to README](../README.md)

## Prerequisites

Install Visual Studio Code with the PlatformIO extension, or PlatformIO Core. A USB data cable for each controller is required for firmware upload. Obtain the source repository and keep the firmware folders and `shared/` directory in their original relative locations.

## Build and flash

Open a terminal at the repository root:

```sh
pio run -d feather
pio run -d crowpanel
```

The earlier projects use the Arduino framework, `adafruit_feather_esp32_v2` and `esp32-s3-devkitc-1` PlatformIO board definitions. The CrowPanel uses LovyanGFX. Use the dependency versions and memory configuration in the final `platformio.ini` files rather than replacing them with generic settings.

Disconnect external power and isolate UART signal wires before programming either board. Connect only the board being programmed using an intact USB data cable. Upload separately:

```sh
pio run -d feather -t upload
pio run -d crowpanel -t upload
```

If multiple serial devices are present, select the correct port using `--upload-port COMx` on Windows or the corresponding device on other systems. Disconnect computer USB before restoring external power and UART connections. See [wiring](wiring.md).

## Controls

| Input | Typical behavior |
|---|---|
| Left / right button | Flipper; cycle board when selecting |
| Both buttons | Open selection, confirm board or launch depending on state |
| Hold both during play | Return to board selection |

## Serial testing

With the CrowPanel connected independently to the computer, open its PlatformIO Serial Monitor at 115200 baud. Earlier diagnostic firmware accepts newline-terminated `B,0` through `B,3` messages and keyboard shortcuts including `f` for performance output. Verify the final command handler before using those shortcuts.

```sh
pio device monitor -b 115200
```

## Browser preview and tests

If the final repository retains `preview/pinball.html` and its WebAssembly assets, serve them locally from the repository root using `python -m http.server 8000`, then open `http://localhost:8000/preview/pinball.html`. Earlier versions include native C++ regression tests in `tests/`. Follow the final repository's test runner or build instructions. Browser parity and final test results are not established by the supplied documentation package.

## Hardware acceptance checks

Confirm that the board menu appears, both physical buttons work, all three boards can be selected, the ball launches and collides correctly, scores update, and high scores survive a restart. Capture active gameplay performance using the procedure in [performance engineering](performance.md).
