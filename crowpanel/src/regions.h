#pragma once
#include "../../shared/button_menu.h"
#include <stdint.h>
#include <string.h>

namespace cabinet {
using namespace pinball;
struct Scene {
  Game g;
  ButtonMenu menu;
  uint32_t stamp = 0;
};
struct Box {
  int x, y, w, h;
  bool hits(Box b) const { return x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h; }
  int area() const { return w * h; }
};
constexpr Box full = {0, 0, 480, 800}, panelArea = {0, 224, 480, 412};
constexpr Box seating[] = {
    {0, 54, 132, 192}, {348, 54, 132, 192}, {0, 246, 26, 542}, {454, 246, 26, 542}};
inline Box disk(int x, int y, int r) { return {x - r, y - r, r * 2 + 1, r * 2 + 1}; }
inline Box ball(const Game &g) { return disk(int(screenX(g.p.x)), int(screenY(g.p.y)), 12); }
inline Box batBox(int i) { return {i ? 225 : 129, 655, 94, 89}; }
inline Box targetBox(const Game &g, int i) {
  V p = g.target(i);
  return disk(int(screenX(p.x)), int(screenY(p.y)), 30);
}
inline int countdown(const Game &g) { return g.state == Playing ? (g.saveTicks + 239) / 240 : 0; }
inline int pose(const Crowd &c) {
  if (c.reaction > 0)
    return 1 + (c.clock / 12) % 8;
  if (c.reaction < 0)
    return -1 - (c.reaction < -400 ? (432 + c.reaction) / 8 : 4);
  return 0;
}
struct Damage {
  Box list[48];
  int count = 0;
  void add(Box b) {
    int endX = b.x + b.w, endY = b.y + b.h;
    if (b.x < 0)
      b.x = 0;
    if (b.y < 0)
      b.y = 0;
    b.w = (endX > 480 ? 480 : endX) - b.x;
    b.h = (endY > 800 ? 800 : endY) - b.y;
    if (b.w <= 0 || b.h <= 0)
      return;
    for (int i = 0; i < count;) {
      Box a = list[i];
      if (!a.hits(b)) {
        ++i;
        continue;
      }
      int x = a.x < b.x ? a.x : b.x, y = a.y < b.y ? a.y : b.y;
      Box u{x, y, (a.x + a.w > b.x + b.w ? a.x + a.w : b.x + b.w) - x,
            (a.y + a.h > b.y + b.h ? a.y + a.h : b.y + b.h) - y};
      // A thin side strip crossing a header mustn't cause a screen-sized blit.
      if (u.area() > a.area() + b.area() + 256) {
        ++i;
        continue;
      }
      b = u;
      list[i] = list[--count];
      i = 0;
    }
    if (count == 48) {
      count = 1;
      list[0] = full;
    } else
      list[count++] = b;
  }
  void compare(const Scene &old, const Scene &now) {
    const Game &a = old.g, &b = now.g;
    if (a.board != b.board) {
      add(full);
      return;
    }
    Box p = ball(a), q = ball(b);
    if (p.x != q.x || p.y != q.y) {
      add(p);
      add(q);
    }
    for (int i = 0; i < 2; i++)
      if (a.flip[i] != b.flip[i])
        add(batBox(i));
    if (a.score != b.score || a.lives != b.lives)
      add({0, 12, 330, 32});
    if (a.best != b.best)
      add({277, 761, 160, 27});
    if (a.state != b.state || old.menu.open != now.menu.open) {
      if (a.state >= Over || b.state >= Over || old.menu.open || now.menu.open)
        add(panelArea);
      add({100, 553, 280, 116});
      add({0, 757, 480, 43});
    }
    if (now.menu.open && old.menu.selected != now.menu.selected) {
      add({54, 299 + old.menu.selected * 72, 372, 62});
      add({54, 299 + now.menu.selected * 72, 372, 62});
    }
    if (b.state >= Over && (a.gravityIndex != b.gravityIndex || a.best != b.best))
      add(panelArea);
    if (countdown(a) != countdown(b))
      add({28, 764, 149, 30});
    if (a.savedBall != b.savedBall)
      add({137, 635, 175, 35});
    bool td = (a.touchdownTicks > 0) != (b.touchdownTicks > 0);
    for (int i = 0; i < b.targetCount(); i++)
      if ((a.cooldown[i] > 0) != (b.cooldown[i] > 0) ||
          (b.board == 0 && (td || ((a.lights ^ b.lights) & (1 << i)))))
        add(targetBox(b, i));
    if (!b.board && td)
      add({100, 381, 248, 27});
    if (b.board == 2 && (a.yards != b.yards || td))
      add({143, 511, 162, 45});
    if (b.board == 1) {
      if (a.runs != b.runs)
        add({149, 196, 149, 34});
      for (int i = 0; i < 3; i++)
        if ((a.runners ^ b.runners) & (1 << i))
          add(disk(359 - i * 136, i == 1 ? 338 : 474, 13));
    }
  }
};

// Portrait (x,y) maps to native (799-y,x) at LovyanGFX rotation 1.
// Stage contiguous source spans, transpose in internal RAM, then write
// contiguous destination spans. No reads from the display framebuffer.
struct Transpose {
  alignas(16) uint16_t tile[16][64];
  template <class Flush>
  void copy(Box b, const uint16_t *src, uint16_t *dst, bool swap, Flush flush) {
    for (int left = b.x; left < b.x + b.w; left += 16) {
      int width = b.x + b.w - left;
      if (width > 16)
        width = 16;
      for (int top = b.y; top < b.y + b.h; top += 64) {
        int height = b.y + b.h - top;
        if (height > 64)
          height = 64;
        for (int row = 0; row < height; row++) {
          const uint16_t *p = src + (top + row) * 480 + left;
          for (int col = 0; col < width; col++) {
            uint16_t v = p[col];
            tile[col][height - 1 - row] = swap ? __builtin_bswap16(v) : v;
          }
        }
        for (int col = 0; col < width; col++)
          memcpy(dst + (left + col) * 800 + 800 - top - height, tile[col], height * 2);
      }
      flush(800 - b.y - b.h, left, b.h, width);
    }
  }
};
} // namespace cabinet
