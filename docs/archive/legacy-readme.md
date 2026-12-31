# Washington three-board pinball • 480 × 800

Two PlatformIO firmware projects plus a standalone browser test. The browser runs the same C++ physics engine as the display through WebAssembly, not a JavaScript reimplementation.

## v12 cabinet update

Read [PERFORMANCE.md](PERFORMANCE.md) for the CrowPanel upload procedure, USB keys, driver investigation, regression results and measurement checklist. Only the CrowPanel needs an update. Keep the Feather firmware, physical controls and 12 MHz clock. The cabinet uses the two buttons and has touch disabled. Press both, release, cycle with left or right, then press both to start.

## Browser and Feather setup (Windows)
1. Extract the entire ZIP. Keep the directory layout intact.
2. Open `preview/pinball.html` in Chrome or Edge. Click **Start Game** or press Enter. Tap **Launch** or press Space. Use the arrow keys, on-screen left and right controls or Feather buttons to flip. Tap Pause or press P to pause and resume. Use R to return to the menu. The flippers never launch or restart.
3. Open `feather` as a folder in VS Code/PlatformIO; upload firmware to the Feather. Buttons: GPIO12 left, GPIO27 right; NO to GPIO, COM to GND. Existing powered STEMMA speaker signal GPIO14. Disconnect old LED from GPIO27 and unused servo wires. No OLED or launcher switch.
4. Close PlatformIO Serial Monitor. To connect physical controls, click Connect Feather USB in Chrome/Edge and select the correct COM port. If Web Serial is unavailable for file://, open PowerShell in the `preview` folder and run `py -m http.server 8000`, then visit http://localhost:8000/pinball.html. Stop server with Ctrl+C. Browser uses 115200 baud. Sound events are sent back to Feather; computer audio is optional. No other browser permissions required besides explicit serial port selection.
5. Serial Monitor can also test input: `B,0` idle, `B,1` left, `B,2` right, `B,3` both. Send `S,1` through `S,4` with newline to test sounds. Button-state packets repeat every 20ms.

## Display

The cabinet uses rotation 1 with the supplied Basic V3.0 pin profile, 4 MB flash and 8 MB OPI PSRAM. The old touch header is unused. The following wiring note is retained for new builds.

Provisional wired UART: Feather GPIO13 TX -> CrowPanel RX IO44; Feather GPIO25 RX -> CrowPanel TX IO43; common GND. Manufacturer documents the exposed UART as UART0 shared with programming USB. DO NOT wire Feather TX until the schematic/revision confirms that the on-board USB-UART bridge output will not contend, or a safe isolation method is established. Unplugging USB alone may not isolate its output. If not safe, prefer ESP-NOW (requires changing transport on both boards) or another verified interface; the protocol/game core can be retained. Keep external 5V power and 3.3V signal wiring separate; never connect 5V to UART pins. Use USB power for independent initial testing, not two power sources to the same board. Leave power pins in the communication connector unconnected. Verify physical pin order, not wire color. GPIO13 is also the Feather's onboard red LED; it may flicker with traffic. GPIO12 is a strapping pin; move button if boot issues occur.

## Protocol
115200 baud, 8N1, ASCII newline-delimited.
- Feather -> game: `B,<mask>\n` mask 0..3, left=1 right=2. Immediate updates + heartbeat every 20ms. Release virtual inputs if no valid packet for 250ms.
- Game -> Feather: `S,<code>\n` code 1 scoring target, 2 flipper collision, 3 drain, 4 launch. The Feather uses its existing powered speaker, not a bare passive speaker directly on GPIO.
- Mask 3 raises both flippers. Source definitions for event bits and tones live in `shared/audio.h`.

## Playfield and settings

Each game starts with three balls. Launch speeds vary slightly by ball so each serve follows a different path. Gravity cycles through Low (490), Medium (580) and High (670) in playfield units per second squared. On the Seahawks field, hitting all three different bumpers lights them for a 600-point touchdown bonus and resets the lights. Progress carries between balls. Silver posts and green lane dividers score 50, green guides score 25 and pop bumpers score 100. A slow ball stuck above the flippers receives a nudge. The cabinet and browser each keep their own per-board best scores across gravity settings and last selected gravity. Browser storage depends on the browser and file origin. The cabinet saves records to Preferences outside active play and saves board and gravity changes as the display receives them.

## Rebuild and test

The shared engine runs at 240 Hz. Edit `shared/game.h` for dynamics, `shared/rails.inc` for rail endpoints, radius and type, and `shared/ui.h` for actions, hit areas and the table-to-screen transform. Both renderers read the same collider geometry. The browser draws gradients and lighting. The cabinet uses RGB565 sprite primitives. Edit `preview/template.html` for browser presentation. The generated HTML includes its WASM bytes and runs offline.

Install Python 3, LLVM Clang with WebAssembly support and LLD (tested with Clang 19). Put clang++ and wasm-ld on PATH. Run from the extracted project root.

```sh
python preview/build.py
g++ -std=c++11 -O2 -ffp-contract=off tests/test.cpp -o test
./test
g++ -std=c++11 -O2 -ffp-contract=off tests/trace.cpp -o trace
node tests/parity.cjs ./trace
```

On Windows use `py` for Python and `./test.exe` and `./trace.exe` for the executable paths. The parity test checks the HTML contains the exact compiled module and compares 108,000 steps of native and WASM state. Rebuild the browser and CrowPanel firmware after core changes, and rebuild Feather firmware after sound definition changes. Run `pio run -d crowpanel` and `pio run -d feather` with PlatformIO installed. Actual timing, audio and serial must be checked on the devices.

Optional browser test with Python Playwright and Chromium installed: run `python tests/browser.py` from the root. Set the CHROMIUM environment variable to override the Playwright browser path.

## Choose a board in the browser

Open Settings, tap Board to cycle through Seahawks, Mariners and Cougars, then Back and Start Game. The board is saved locally on each device. Settings are available from the main menu and game-over screen. To switch during a game, pause and choose Main Menu to abandon the game first.

Mariners uses the shared launch orbit, flippers and lower guides with nine baseball targets and a different set of field rails. Each hit advances the batter and all runners by the number of bases shown. Yellow bases show runners. Hits earn 100 per base, including 400 for HR. Each run adds 500. OUT clears the bases without costing a ball. A drain costs one ball and keeps the runners. Green scoring guides still award 25. All three playfields have independent records and share a gravity setting.

## Flipper control

All three tables use 70-unit flippers with a 33.8-unit clear gap at rest. The lower triangular guides leave room for the ball to roll toward the heel.

- Catch by raising the receiving flipper before the ball arrives and holding it up. Allow roughly 110 ms for a full rise. A ball that reaches the upper face rolls into the pocket. A center drain can still miss both bats.
- Pass from a cradle by holding the opposite flipper up, releasing the source flipper briefly (try 0.15–0.25 seconds) and giving the source button a short tap (try 50–100 ms). Keep the receiver held. A short stroke next to the ball gets a gravity-adjusted pass assist. The ball travels under the normal collision and gravity rules after release.
- Shoot by releasing a cradled ball and letting it roll farther out toward the tip. Press and follow through for longer than 140 ms. A press between about 110 and 140 ms blends out the pass assist. Timing and contact location matter. Once raised, the flipper settles back into catching mode.
- Keyboard and Feather use the same left and right inputs. For simultaneous on-screen controls use multitouch or combine a key with a mouse click.

Run the dedicated flipper tests from the project root using `g++ -std=c++11 -O2 -ffp-contract=off tests/flippers.cpp -o flippers` and then `./flippers`. These are controlled simulations on both tables in both directions at all three gravity settings. They do not measure physical input latency.

## Side-lane clearance

The ball diameter is 20 playfield units. Mariners upper side guides now leave 34 units of clearance. The lower angled side guides on both boards leave 33 units. The narrowest section under the triangular guides has about 30.6 units. The upper Seahawks deflectors remain joined to the walls to redirect the launch. A ball nearly stationary for 0.15 seconds in the side-guide area receives a slight lateral nudge. This excludes the flipper pockets.

Run `g++ -std=c++11 -O2 -ffp-contract=off tests/clearance.cpp -o clearance` and then `./clearance` from the project root. The test checks collision geometry and 5,184 simulated side-lane drops across all three boards and all three gravity settings.

## Midfield markers

The stadium boards use unbranded midfield markings. No team logo artwork is included.

## Crowd and launch protection

All three boards use the same pixel crowd poses and timing in shared/crowd.h. Fans jump with arms raised on scoring and slump after an actual lost ball. Reactions pause with gameplay. A protected drain keeps the ball count and does not trigger a loss reaction. The crowd sits outside the collision area.

On Mariners and Cougars each ball starts with five seconds of protection, counted in active simulation time. If it drains during that interval, tap Relaunch or press Space for a different serve without losing a ball. The replacement does not get another save. Scores and runners are retained. The launch speeds were tuned per gravity level so all three balls and their replacements can be caught.

Run `g++ -std=c++11 -O2 -ffp-contract=off tests/serve.cpp -o serve` and then `./serve` for the launch, reaction and catch tests. Check display performance with the additional crowd graphics on the physical panel.

The crowd uses an overhead view with inward-facing rows and diagonal corner seats. The two renderers share the pixel poses. Run `g++ -std=c++11 tests/crowd.cpp -o crowdtest` and `./crowdtest` to check screen bounds and the browser drawing buffer across all three boards and every reaction pose.

## Washington State Cougars

The Pullman board has four staggered yardage bumpers and eight angled guides. Each hit adds 10, 20, 30 or 40 yards and scores five points per yard. The drive meter carries over between balls. Reaching or passing 100 yards awards a 700-point touchdown, then the next drive starts at zero. Guide hits score 25 or 50 points without adding yards. The board has its own high score, crimson crowd, and five-second ball save. The common launch orbit, flipper geometry and controls are shared with the other two tables.

The Pullman board uses an unbranded midfield roundel.

## Physical cabinet controls
- Main menu / game over: press both flipper buttons to open the board selector.
- During play: hold both for 0.75 seconds to open the selector; short simultaneous presses still operate both flippers.
- In selector: release both first, tap and release left/right to cycle (wraps); press both to confirm, start a new game and launch. The current game is abandoned on confirmation.
- Between balls: tap both and release to launch; hold both for 0.75 seconds for the board selector.
- CrowPanel touch initialization and polling are disabled; RGB pixel clock is 12 MHz per hardware test. Feather firmware and serial protocol are unchanged. The browser retains mouse/keyboard controls and uses the same shared button controller.
