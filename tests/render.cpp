// Linux host regression. Uses genuine LovyanGFX sprites without any panel IO.
#include <LovyanGFX.hpp>
#include <lgfx/v1/panel/Panel_FrameBufferBase.hpp>
#include "../crowpanel/src/renderer.h"
#include "../crowpanel/src/controls.h"
#include <cassert>
#include <cstdlib>
using namespace cabinet;
static lgfx::LGFX_Sprite work, ref;
static uint16_t base[480 * 800], scan[480 * 800];
static Renderer r;
static Transpose block;
// Run LovyanGFX's real rotated sprite push against RAM as an independent
// orientation and byte-order reference. No ESP32 driver code runs here.
struct MemoryPanel : lgfx::Panel_FrameBufferBase {
  uint16_t pixels[480][800] = {};
  uint8_t *rows[480];
  void writeCommand(uint32_t, uint_fast8_t) override {}
  void writeData(uint32_t, uint_fast8_t) override {}
  MemoryPanel() {
    auto c = config();
    c.memory_width = c.panel_width = 800;
    c.memory_height = c.panel_height = 480;
    config(c);
    setColorDepth(lgfx::color_depth_t::rgb565_2Byte);
    for (int i = 0; i < 480; i++)
      rows[i] = reinterpret_cast<uint8_t *>(pixels[i]);
    _lines_buffer = rows;
  }
};
static MemoryPanel mem;
static lgfx::LGFX_Device screen;
static void driverTest() {
  screen.setPanel(&mem);
  screen.setRotation(1);
  auto p = static_cast<uint16_t *>(work.getBuffer());
  for (int i = 0; i < 480 * 800; i++)
    p[i] = i * 17 + 45;
  Box a{25, 29, 431, 750};
  screen.setClipRect(a.x, a.y, a.w, a.h);
  work.pushSprite(&screen, 0, 0);
  block.copy(a, p, scan, false, [](int, int, int, int) {});
  assert(memcmp(scan, mem.pixels, sizeof(scan)) == 0);
}
static int frames = 0;
static long long bytes = 0, playing = 0;
static void check(const Scene &s, bool count = false) {
  r.draw(work, base, s);
  auto p = static_cast<uint16_t *>(work.getBuffer());
  for (int i = 0; i < r.dirty.count; i++) {
    Box a = r.dirty.list[i];
    block.copy(a, p, scan, false, [](int x, int y, int w, int h) {
      assert(x >= 0 && y >= 0 && x + w <= 800 && y + h <= 480);
    });
    if (count)
      bytes += a.area() * 2;
  }
  if (count)
    ++playing;
  Painter<lgfx::LGFX_Sprite> expected(ref, s);
  expected.background();
  expected.overlay(full, r.sections);
  auto q = static_cast<uint16_t *>(ref.getBuffer());
  for (int y = 0; y < 800; y++)
    for (int x = 0; x < 480; x++) {
      if (q[y * 480 + x] != scan[x * 800 + 799 - y] || q[y * 480 + x] != p[y * 480 + x]) {
        printf(
            "Mismatch frame=%d board=%d state=%d x=%d y=%d expected=%04x actual=%04x scan=%04x\n",
            frames, s.g.board, s.g.state, x, y, q[y * 480 + x], p[y * 480 + x],
            scan[x * 800 + 799 - y]);
        exit(1);
      }
    }
  frames++;
}
int main() {
  for (auto f : {&work, &ref}) {
    f->setColorDepth(16);
    assert(f->createSprite(480, 800));
    f->setTextWrap(false, false);
  }
  driverTest();
  for (int pose = -5; pose <= 8; pose++) {
    Crowd fans;
    fans.clock = pose > 0 ? (pose - 1) * 12 : 0;
    fans.reaction = pose < 0 ? -432 + (-pose - 1) * 8 : pose;
    spectators(fans, 0, [](int x, int y, int w, int h, int) {
      for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++) {
          int owners = 0;
          for (Box z : seating)
            owners += z.hits({i, j, 1, 1});
          assert(owners == 1);
        }
    });
  }
  Scene s;
  check(s);
  check(s);
  assert(!r.dirty.count);
  for (int board = 0; board < 3; board++) {
    s.menu.show(s.g);
    check(s);
    s.menu.selected = board;
    check(s);
    s.menu.update(s.g, 0);
    s.menu.update(s.g, 3);
    check(s);
    for (int k = 0; k < 360; k++) {
      for (int j = 0; j < 8; j++)
        s.g.step((k / 11) % 4);
      check(s, true);
      if (s.g.state == Ready) {
        s.g.act(Launch);
        check(s);
      }
      if (s.g.state == Over)
        break;
    }
    for (int i = 0; i < 12; i++) {
      s.g.p = {float(18 + i * 39), float(150 + i * 51)};
      s.g.lights = i % 8;
      s.g.runners = i % 8;
      s.g.runs = i;
      s.g.yards = i * 5;
      s.g.score = i * 100;
      s.g.best = i * 120;
      s.g.touchdownTicks = i % 2;
      s.g.cooldown[i % s.g.targetCount()] = .1f;
      check(s);
    }
    s.g.state = Playing;
    check(s);
    s.g.act(Pause);
    check(s);
    s.g.gravityIndex = (s.g.gravityIndex + 1) % 3;
    check(s);
    s.g.gravityIndex = 1;
    s.g.act(Resume);
    check(s);
    s.g.state = Ready;
    s.g.savedBall = true;
    check(s);
    s.g.fans.groan();
    for (int k = 0; k < 60; k++) {
      for (int j = 0; j < 8; j++)
        s.g.fans.tick();
      check(s);
    }
    s.g.state = Over;
    s.g.savedBall = false;
    check(s);
    s.g.reset();
    check(s);
  }
  printf("PASS %d pixel comparisons (480x800 each). %lld gameplay samples: %.1f bytes/sample, "
         "%.2f%% of full push.\n",
         frames, playing, double(bytes) / playing, 100. * bytes / playing / 768000);
}
