# Seattle Pinball v12 • CrowPanel performance guide

## Flash and measure

1. Save your current local firmware source. Extract the whole project and open **crowpanel** in PlatformIO. Keep the sibling shared folder. Use your established USB programming setup with the Feather UART isolated for standalone testing. Leave the Feather firmware alone. Build, then Upload without erasing NVS. From the crowpanel directory the commands are `pio run` and `pio run -t upload`.
2. Open Serial Monitor at **115200**, newline or CRLF. Capture the boot line including path and swap. Expect **path=native**. A red display with an ERROR line indicates initialization failure. An idle menu can correctly report zero FPS because no pixels changed.
3. Send **b**, wait for release, use **a** or **d** to select a board and **b** to launch. Test at least 30 seconds on each board. Exercise both flippers, score, watch a crowd reaction, drain, then relaunch. Hold both for 0.75 s to return to selection. Check colors, portrait orientation, old ball positions, edge lanes, score text and flipper tips. Watch for split frames, shaking, horizontal shifts or freezes. Check gravity and records after a reboot following game over.
4. Repeat with your existing physical controls and speaker in the normal cabinet setup. Check fast taps, held catches, both-button gestures and sounds. Keep your normal precautions for USB and the shared UART.
5. Return the boot line and **five consecutive PERF lines per board during moving-ball play**. Identify the board, USB or Feather, and any visible issue. Include one board switch separately. For regular play look for at least 20 changed frames/s, draw plus push under 50 ms, steps/s near 240 and dropped and soundDrops at zero. Averages can hide spikes, so check maxFrame and maxAge too.
6. If native looks wrong, append `-DPINBALL_FORCE_CLIP` to the existing build_flags line in crowpanel/platformio.ini and rebuild. This keeps incremental drawing and uses clipped LovyanGFX pushes. Send matching samples for the same board. Remove that flag to restore auto detection. Leave the RGB clock and timings unchanged.

### USB test keys

Send one lowercase command per line. The supplied ZIP only had B packets, so these bindings were added from the behavior described in the notes. Custom shortcuts from an unshared build may differ.

| Input | Effect |
|---|---|
| a or l, d or r | Tap left, right for 75 ms |
| b or one space, h | Tap both, hold both for 900 ms |
| 0, 1, 2, 3 | Latch neither, left, right, both. Send 0 to release |
| m, g | Open board selector, cycle gravity low / medium / high |
| p, x | Pause or resume in play, abandon game and reset to menu |
| v | Toggle PERF reporting |
| B,0 through B,3 | Original Feather mask with 250 ms timeout |

USB and Feather share the existing serial stream. Keyboard masks combine with physical input. The Feather accepts only complete S,1 through S,4 lines and ignores diagnostics. A 1024-byte TX ring keeps reports off the critical path. Sound events get priority when enqueuing, but a report already on the wire can add about 20–25 ms at 115200 baud. Use v for a comparison with diagnostics off.

## Why v11 stalled

The cabinet measurement was **75.9 ms drawing + 283.1 ms pushing = 359 ms per frame**, consistent with 2.8 FPS. The push consumed 78.9% of that interval. A 768,000-byte payload divided by 283.1 ms is 2.71 MB/s of useful image data. Reading the sprite and writing the destination alone move at least 1,536,000 bytes per full push, before cache traffic, drawing and continuous scanout. These numbers do not measure raw PSRAM throughput. The profile cannot separate cache misses, bus contention and CPU conversion costs.

The attachment caps each loop at 50 ms. The measurement notes describe a later 250 ms cap and extra instrumentation. Even 250 ms loses about 109 ms per 359 ms iteration and predicts roughly 167 steps/s, close to the observed 166.4. Raising that limit alone would still leave the same 359 ms gaps between pictures.

### Driver evidence

The ZIP specified ^1.2.0 with no installed library or lockfile. The exact release on the cabinet is unknown. v12 pins the inspected [LovyanGFX 1.2.7 source](https://github.com/lovyan03/LovyanGFX/tree/1.2.7/src/lgfx/v1). The links below refer to that tag.

- [LGFX_Sprite.hpp](https://github.com/lovyan03/LovyanGFX/blob/1.2.7/src/lgfx/v1/LGFX_Sprite.hpp#L421) sends a pixelcopy descriptor through [pushImage](https://github.com/lovyan03/LovyanGFX/blob/1.2.7/src/lgfx/v1/LGFXBase.cpp). The destination clips before writing.
- [Panel_FrameBufferBase.cpp](https://github.com/lovyan03/LovyanGFX/blob/1.2.7/src/lgfx/v1/panel/Panel_FrameBufferBase.cpp#L364) uses the opaque row memcpy shortcut at rotation zero with matching formats. Rotation 1 goes through transformed pixel copying. Adjacent destination pixels sample portrait rows 960 bytes apart. This is a poor cache access pattern across 384,000 pixels. The [framebuffer DMA functions](https://github.com/lovyan03/LovyanGFX/blob/1.2.7/src/lgfx/v1/panel/Panel_FrameBufferBase.hpp#L38) do not implement a rotating blitter.
- [Panel_RGB.cpp](https://github.com/lovyan03/LovyanGFX/blob/1.2.7/src/lgfx/v1/platforms/esp32s3/Panel_RGB.cpp#L41) configures RGB565 and builds its row table over the bus buffer, rounding width to four pixels. At 800 pixels the stride is exactly 1600 bytes. Width padding is not a likely cause. Matching 16-bit sprite and panel formats normally need no color conversion. The boot probe checks two asymmetric pixels for rotation, stride and optional byte swap.
- [Bus_RGB.cpp](https://github.com/lovyan03/LovyanGFX/blob/1.2.7/src/lgfx/v1/platforms/esp32s3/Bus_RGB.cpp#L199) allocates PSRAM, sets up circular GDMA scanout, and exposes this buffer through getDMABuffer(0). The CPU still performs the sprite copy synchronously. [display()](https://github.com/lovyan03/LovyanGFX/blob/1.2.7/src/lgfx/v1/panel/Panel_FrameBufferBase.cpp#L111) performs cache writeback on the S3. Passing an entire thin vertical rectangle can flush intervening rows, so narrow updates use individual native row ranges.
- [ELECROW panel specifications](https://www.elecrow.com/esp32-display-7-inch-hmi-display-rgb-tft-lcd-touch-screen-support-lvgl.html) and [Espressif RGB bandwidth guidance](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/lcd/rgb_lcd.html) inform the design. CPU and scanout compete for external memory. The existing 12 MHz request and porches imply **12,000,000 / (928 × 525) ≈ 24.63 complete scans/s** and roughly 18.9 MB/s of active RGB565 data. Actual clock and refresh were not probed. An application can publish 30 frames/s here, but 30 or 60 complete visible refreshes/s would require different timing. The cabinet was unstable at 24 MHz, so v12 keeps every pin and timing value.

## Architecture choice

| Approach | Tradeoff |
|---|---|
| Full portrait push | Simplest, repeats the measured bottleneck |
| Full native redraw or alternating display buffers | Better locality or tear control, but still touches the entire field. Buffer flipping also needs synchronized driver support and coherent unchanged areas |
| Draw primitives into live RGB memory | Avoids staging, risks visible erasure and half-drawn objects |
| Clipped sprite push | Familiar public API, still uses rotated pixel sampling. Included as fallback |
| **Cached board and tiled native updates** | Keeps completed patches offscreen until ready and makes CPU work proportional to changes. Requires the validated driver layout |

Only the current field, rails and fixed markings are cached. The static cache, persistent working sprite and driver buffer use about **2,304,000 bytes** total plus allocator overhead, an extra 768,000 bytes over v11. Caching all three fields would use another 1,536,000 bytes for infrequent switches. A full rebuild happens at boot and when the selected board changes. That transition can take longer and skip early launch images.

Each snapshot is compared with the last rendered scene. Old and new ball footprints, complete flipper sweeps, lights, timers, runners, yardage, labels and menus produce bounded rectangles. Nearby overlapping regions merge when economical. Each patch starts with the static pixels, then redraws intersecting layers in order. Unchanged screens need no transfer. One of four crowd sections advances per update during reactions, roughly 7.5 updates/s per section at 30 publishes/s. This intentionally staggers the fans.

A 2 KiB aligned internal tile stages 16 × 64 pixels, reads short contiguous portrait runs and writes contiguous spans at native (799 − y, x). The working image stays in portrait coordinates. Only finished regions go to the live framebuffer. This avoids a visible background erase pass. Scanout can still cross a write, so hardware tearing is possible.

The Arduino loop on core 1 owns input, game, audio events and the 240 Hz fixed-step accumulator. A single-slot FreeRTOS queue copies the newest scene at about 30 Hz. Core 0 owns the display after setup and persists settings and records. A slow renderer skips stale snapshots without queuing a backlog. Only counters share a short critical section. The integer clock handles micros wrap and caps one catch-up at 60 ticks. Input, flash writes and PSRAM still share hardware resources. Rendering samples the latest completed simulation state, with no deliberate interpolation delay.

## Reading PERF

Reports cover about two seconds. fps counts changed presents. draw and push are average milliseconds per changed frame, maxFrame is peak combined work, maxAge is peak time from snapshot timestamp through presentation, and rebuilds counts full board builds. bytes/frame counts submitted RGB565 payload including repeated overlaps, excluding cache-line overhead and scanout. rects/frame counts patches. steps/s includes scheduled ticks in menus. physics measures milliseconds per second for fixed ticks including button logic and event collection. maxLoop measures the longest input loop interval. dropped counts milliseconds discarded by the guard. internal and psram are free byte counts. soundDrops counts event ring overflows. path identifies the transfer method.

## Reproduce the host checks

Run from the project root on Linux with GCC, Node, Playwright and Chromium. Supply the path to the unpacked 1.2.7 source tree or a matching PlatformIO library directory.

```sh
set -e
for t in test button_menu serve clearance flippers crowd cabinet trace
do
  g++ -std=c++11 -O2 -ffp-contract=off tests/$t.cpp -o /tmp/$t
  if [ "$t" != trace ]; then /tmp/$t; fi
done
node tests/parity.cjs /tmp/trace
CHROMIUM=/path/to/chromium python tests/browser.py
bash tests/run_renderer.sh /path/to/LovyanGFX-1.2.7
```

All listed host checks passed, including 108,000 native/WASM steps. The renderer test compared a clipped rotation-1 LovyanGFX push with the tiled copy in RAM. It also checked 1,328 complete 480 × 800 pixel images against full recomposition using the same crowd phases. A separate comparison against the attached v11 drawing function matched all pixels in 15 still scenes spanning three boards and five states. In 1,080 scripted gameplay snapshots over the three boards, submitted payload averaged **34,472.3 bytes per sample**, 4.49% of the old full push. This measures logical bytes per sample, including any unchanged samples. It does not predict a proportional speedup. Hardware FPS, scanout stability, UART latency and actual heap margins still require cabinet measurements.

## Firmware build verification

The CrowPanel application compiled, linked and produced an ESP32-S3 image with a 4 MB flash header. The link map uses qio_opi. PlatformIO reported 396,485 of 1,310,720 application bytes and 25,832 bytes of static RAM. Runtime PSRAM, stacks, driver buffers and heap allocations are separate.

The standard registry framework download returned HTTP 403 here. The verification build used a separate local copy of the PlatformIO 6.9.0 platform with the unused RISC-V ULP tool download skipped, Espressif's official Arduino-ESP32 2.0.17 release files for ESP32-S3, Xtensa GCC 8.4.0 (2021r2 patch 5), LovyanGFX 1.2.7 and esptool 4.5.1. The project sources and hardware flags were identical. The distributed platformio.ini uses normal registry dependencies. A clean registry install was not verified here.

The file build-v12/crowpanel-app.bin is the compiled application for reference. It contains no bootloader, partition table or saved settings. **Do not flash it at address zero.** Use PlatformIO Upload from the source project for the regular installation. The checksum in build-v12/SHA256SUMS covers this specific build.
