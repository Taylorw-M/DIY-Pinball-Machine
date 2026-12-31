#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "renderer.h"
#include "controls.h"
// RGB pin/timing data: Elecrow 7-inch Basic V3.0 official example.
class Screen : public lgfx::LGFX_Device {
  lgfx::Bus_RGB bus;
  lgfx::Panel_RGB panel;

public:
  uint16_t *pixels() { return reinterpret_cast<uint16_t *>(bus.getDMABuffer(0)); }
  void flush(int x, int y, int w, int h) {
    // Panel_FrameBufferBase::display expects native coords. Narrow ranges
    // otherwise include up to 1598 unchanged bytes between successive rows.
    if (w >= 400)
      panel.display(x, y, w, h);
    else
      for (int i = 0; i < h; i++)
        panel.display(x, y + i, w, 1);
  }
  Screen() {
    auto b = bus.config();
    b.panel = &panel;
    const int8_t pins[] = {15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45};
    b.pin_d0 = pins[0];
    b.pin_d1 = pins[1];
    b.pin_d2 = pins[2];
    b.pin_d3 = pins[3];
    b.pin_d4 = pins[4];
    b.pin_d5 = pins[5];
    b.pin_d6 = pins[6];
    b.pin_d7 = pins[7];
    b.pin_d8 = pins[8];
    b.pin_d9 = pins[9];
    b.pin_d10 = pins[10];
    b.pin_d11 = pins[11];
    b.pin_d12 = pins[12];
    b.pin_d13 = pins[13];
    b.pin_d14 = pins[14];
    b.pin_d15 = pins[15];
    b.pin_henable = 41;
    b.pin_vsync = 40;
    b.pin_hsync = 39;
    b.pin_pclk = 0;
    b.freq_write = 12000000;
    b.hsync_polarity = 0;
    b.hsync_front_porch = 40;
    b.hsync_pulse_width = 48;
    b.hsync_back_porch = 40;
    b.vsync_polarity = 0;
    b.vsync_front_porch = 1;
    b.vsync_pulse_width = 31;
    b.vsync_back_porch = 13;
    b.pclk_active_neg = 1;
    b.de_idle_high = 0;
    b.pclk_idle_high = 0;
    bus.config(b);
    auto p = panel.config();
    p.memory_width = p.panel_width = 800;
    p.memory_height = p.panel_height = 480;
    panel.config(p);
    panel.setBus(&bus);
    setPanel(&panel);
  }
} lcd;
lgfx::LGFX_Sprite frame(&lcd);
using namespace cabinet;
static Scene live;
static Input input;
static cabinet::Timer clock240;
static QueueHandle_t scenes;
static Preferences prefs;
static Renderer renderer;
static Transpose transpose;
static uint16_t *base, *nativePixels;
static bool swap565 = false, direct = false;
static const char *const recordKeys[] = {"best", "marBest", "cougBest"};
static constexpr uint32_t period = 33333;
static uint32_t lastPublish = 0;
static bool diagnostics = true;
struct VideoStats {
  uint32_t frames = 0, draw = 0, push = 0, bytes = 0, rects = 0, peak = 0, age = 0, rebuilds = 0;
};
static VideoStats video;
static portMUX_TYPE statsMux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t steps = 0, physicsUs = 0, maxLoop = 0, dropped = 0, reportsAt = 0;
static uint32_t soundOverflow = 0;
static char sounds[64];
static unsigned head = 0, tail = 0;

// LCD ownership passes permanently to the display task after setup.
static bool probe() {
  nativePixels = lcd.pixels();
  if (!nativePixels || lcd.width() != 480 || lcd.height() != 800)
    return false;
  // Validate stride, channel order and rotation using the actual driver.
  for (int i = 0; i < 2; i++) {
    int x = i ? 474 : 13, y = i ? 791 : 119;
    uint16_t ink = i ? 0xe72a : 0x19e3;
    lcd.drawPixel(x, y, ink);
    frame.drawPixel(x, y, ink);
    auto src = static_cast<uint16_t *>(frame.getBuffer())[y * 480 + x];
    auto dst = nativePixels[x * 800 + 799 - y];
    if (!i)
      swap565 = src != dst;
    if ((swap565 ? __builtin_bswap16(src) : src) != dst)
      return false;
  }
  return true;
}

static void save(const Game &g) {
  static int prior[3] = {-1, -1, -1}, board = -1, gravity = -1;
  if (board != g.board) {
    board = g.board;
    prefs.putInt("board", board);
  }
  if (gravity != g.gravityIndex) {
    gravity = g.gravityIndex;
    prefs.putInt("level", gravity);
  }
  for (int i = 0; i < 3; i++) {
    if (i == g.board && g.state == Playing)
      continue;
    int best = i == g.board ? g.best : g.records[i];
    if (prior[i] != best) {
      if (prefs.getInt(recordKeys[i], 0) != best)
        prefs.putInt(recordKeys[i], best);
      prior[i] = best;
    }
  }
}

static void displayTask(void *) {
  static Scene snap;
  bool first = true;
  while (true) {
    if (xQueueReceive(scenes, &snap, portMAX_DELAY) != pdTRUE)
      continue;
    bool rebuild = !renderer.valid || renderer.previous.g.board != snap.g.board;
    uint32_t begin = micros();
    renderer.draw(frame, base, snap);
    uint32_t painted = micros(), bytes = 0;
    for (int i = 0; i < renderer.dirty.count; i++) {
      Box a = renderer.dirty.list[i];
      if (direct) {
        transpose.copy(a, static_cast<uint16_t *>(frame.getBuffer()), nativePixels, swap565,
                       [](int x, int y, int w, int h) { lcd.flush(x, y, w, h); });
      } else {
        // Portable fallback. LovyanGFX clips the sprite before writeImage.
        lcd.setClipRect(a.x, a.y, a.w, a.h);
        frame.pushSprite(0, 0);
        lcd.clearClipRect();
      }
      bytes += 2 * a.area();
    }
    uint32_t end = micros();
    if (bytes) {
      portENTER_CRITICAL(&statsMux);
      ++video.frames;
      video.draw += painted - begin;
      video.push += end - painted;
      video.bytes += bytes;
      video.rects += renderer.dirty.count;
      video.rebuilds += rebuild;
      if (end - begin > video.peak)
        video.peak = end - begin;
      if (end - snap.stamp > video.age)
        video.age = end - snap.stamp;
      portEXIT_CRITICAL(&statsMux);
    }
    if (first) {
      digitalWrite(2, HIGH);
      first = false;
    }
    save(snap.g);
    vTaskDelay(1);
  }
}

static void command(char c) {
  auto &g = live.g;
  if (c == 'v') {
    diagnostics = !diagnostics;
    return;
  }
  if (c == 'm') {
    live.menu.show(g);
    return;
  }
  if (c == 'g')
    g.gravityIndex = (g.gravityIndex + 1) % 3;
  if (c == 'p' && !live.menu.open)
    g.act(g.state == Paused ? Resume : Pause);
  if (c == 'x') {
    live.menu.clear();
    g.reset();
  }
}
static void sendSounds() {
  while (head != tail && Serial.availableForWrite() >= 4) {
    uint8_t msg[] = {'S', ',', uint8_t(sounds[tail]), '\n'};
    Serial.write(msg, 4);
    tail = (tail + 1) % 64;
  }
}
static void report(uint32_t now) {
  uint32_t span = now - reportsAt;
  if (span < 2000000)
    return;
  VideoStats s;
  portENTER_CRITICAL(&statsMux);
  s = video;
  video = VideoStats{};
  portEXIT_CRITICAL(&statsMux);
  float sec = span * 1.e-6f, den = s.frames ? s.frames : 1;
  if (diagnostics) {
    char out[384];
    int n = snprintf(
        out, sizeof(out),
        "PERF fps=%.1f draw=%.2fms push=%.2fms physics=%.2fms/s steps/s=%.1f target=240.0 "
        "maxLoop=%.2fms dropped=%.2fms internal=%u psram=%u bytes/frame=%.0f rects/frame=%.1f "
        "maxFrame=%.2fms maxAge=%.2fms rebuilds=%u soundDrops=%u path=%s\n",
        s.frames / sec, s.draw / (1000.f * den), s.push / (1000.f * den),
        physicsUs / (1000.f * sec), steps / sec, maxLoop * .001f, dropped * .001f,
        unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
        unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)), s.bytes / den,
        s.rects / den, s.peak * .001f, s.age * .001f, unsigned(s.rebuilds), unsigned(soundOverflow),
        direct ? "native" : "clip");
    if (n > 0 && n < int(sizeof(out)) && head == tail && Serial.availableForWrite() >= n + 32)
      Serial.write(reinterpret_cast<uint8_t *>(out), n);
  }
  steps = physicsUs = maxLoop = dropped = soundOverflow = 0;
  reportsAt = now;
}
static void fail(const char *why) {
  Serial.println(why);
  lcd.fillScreen(0xf800);
  digitalWrite(2, HIGH);
  while (true)
    delay(1000);
}
void setup() {
  Serial.setTxBufferSize(1024);
  Serial.begin(115200);
  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);
  lcd.init();
  lcd.setRotation(1);
  prefs.begin("pinball", false);
  auto &g = live.g;
  int selected = prefs.getInt("board", 0);
  g.board = selected >= 0 && selected < 3 ? selected : 0;
  for (int i = 0; i < 3; i++)
    g.records[i] = prefs.getInt(recordKeys[i], 0);
  g.best = g.records[g.board];
  int gravity = prefs.getInt("level", 1);
  g.gravityIndex = gravity >= 0 && gravity < 3 ? gravity : 1;
  frame.setPsram(true);
  frame.setColorDepth(16);
  if (!frame.createSprite(480, 800))
    fail("ERROR sprite");
  frame.setTextWrap(false, false);
  base =
      static_cast<uint16_t *>(heap_caps_malloc(480 * 800 * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!base)
    fail("ERROR static background");
  direct = probe();
#ifdef PINBALL_FORCE_CLIP
  direct = false;
#endif
  scenes = xQueueCreate(1, sizeof(Scene));
  if (!scenes)
    fail("ERROR render queue");
  if (xTaskCreatePinnedToCore(displayTask, "display", 12288, nullptr, 1, nullptr, 0) != pdPASS)
    fail("ERROR display task");
  Serial.printf("PINBALL v12 path=%s swap=%u clock=12000000\n", direct ? "native" : "clip",
                unsigned(swap565));
  clock240.last = reportsAt = micros();
  lastPublish = reportsAt - period;
}
void loop() {
  uint32_t now = micros(), elapsed = now - clock240.last;
  if (elapsed > maxLoop)
    maxLoop = elapsed;
  dropped += clock240.advance(now);
  const uint32_t ms = millis();
  for (int budget = 96; budget > 0 && Serial.available(); --budget) {
    char c = input.receive(char(Serial.read()), ms);
    if (c)
      command(c);
  }
  if (clock240.phase >= 1000000) {
    uint32_t start = micros();
    while (clock240.tick()) {
      int bits = input.sample(ms);
      if (!live.menu.update(live.g, bits))
        live.g.step(bits);
      ++steps;
      int events = live.g.takeEvents();
      for (int i = 0; i < toneCount; i++)
        if (events & (1 << i)) {
          if ((head + 1) % 64 == tail) {
            ++soundOverflow;
            continue;
          }
          sounds[head] = char('1' + i);
          head = (head + 1) % 64;
        }
    }
    physicsUs += micros() - start;
  }
  sendSounds();
  if (now - lastPublish >= period) {
    lastPublish += (now - lastPublish) / period * period;
    live.stamp = now;
    xQueueOverwrite(scenes, &live);
  }
  report(now);
  delay(1);
}
