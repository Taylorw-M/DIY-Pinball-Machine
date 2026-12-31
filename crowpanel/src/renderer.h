#pragma once
#include "regions.h"
#include <math.h>
#include <stdio.h>
#include <initializer_list>

namespace cabinet {
constexpr const char *levels[] = {"LOW", "MEDIUM", "HIGH"};
inline uint16_t color(int r, int g, int b) {
  return uint16_t(((r & 248) << 8) | ((g & 252) << 3) | ((b & 255) >> 3));
}
template <typename Surface> struct Painter {
  Surface &frame;
  const Game &game;
  const ButtonMenu &buttonMenu;
  const uint16_t navy, blue, lime, silver, white;
  Painter(Surface &surface, const Scene &scene)
      : frame(surface), game(scene.g), buttonMenu(scene.menu),
        navy(game.board == 2 ? color(40, 20, 32) : color(3, 25, 48)),
        blue(game.board == 2 ? color(122, 27, 57) : color(16, 52, 88)),
        lime(game.board == 2 ? color(240, 223, 227)
             : game.board    ? color(86, 229, 196)
                             : color(145, 237, 57)),
        silver(color(178, 205, 224)), white(color(245, 252, 255)) {}
  void label(int x, int y, int size, const char *text, uint16_t ink) {
    frame.setTextSize(size);
    frame.setTextColor(ink);
    frame.setCursor(x - int(strlen(text)) * 3 * size, y - 4 * size);
    frame.print(text);
  }
  // Draw with basic sprite primitives so this does not depend on TFT_eSPI
  // extensions.
  void thickLine(int x, int y, int u, int v, int width, uint16_t ink) {
    auto side = unit({float(y - v), float(u - x)}) * (width * .5f);
    int a = lroundf(side.x), b = lroundf(side.y);
    frame.fillTriangle(x + a, y + b, x - a, y - b, u + a, v + b, ink);
    frame.fillTriangle(u + a, v + b, u - a, v - b, x - a, y - b, ink);
  }
  void background() {
    if (game.board == 2) {
      frame.fillScreen(navy);
      for (int i = 0; i < 11; i++) {
        int y = screenY(115 + 50 * i);
        frame.fillRect(46, y, 355, 45, i % 2 ? color(128, 14, 42) : color(149, 23, 52));
        frame.drawFastHLine(46, y, 355, silver);
        for (int n = 1; n <= 4; n++)
          for (int x : {56, 155, 282, 379})
            frame.drawFastHLine(x, y + 9 * n, 8, color(208, 144, 156));
      }
      for (int x : {46, 400})
        frame.drawFastVLine(x, 158, 495, white);
      label(223, 129, 2, "P U L L M A N", white);
      frame.fillCircle(223, 448, 63, navy);
      frame.fillCircle(223, 448, 61, color(180, 183, 190));
      frame.fillCircle(223, 448, 59, color(120, 19, 44));
      frame.fillCircle(223, 448, 56, color(255, 255, 255));
      label(223, 680, 2, "GO COUGS", white);
    } else if (game.board == 1) {
      frame.fillScreen(navy);
      for (int i = 0; i < 10; i++)
        for (int j = 0; j < 18; j++)
          frame.fillRect(32 + 38 * i, 88 + j * 38, 38, 38,
                         (i + j) % 2 ? color(30, 108, 75) : color(22, 92, 66));
      auto dirt = color(190, 125, 76);
      frame.fillCircle(223, 474, 160, dirt);
      frame.fillTriangle(223, 338, 87, 474, 223, 610, dirt);
      frame.fillTriangle(223, 338, 359, 474, 223, 610, dirt);
      frame.fillTriangle(223, 371, 120, 474, 223, 577, color(16, 93, 65));
      frame.fillTriangle(223, 371, 326, 474, 223, 577, color(16, 93, 65));
      for (int side : {-1, 1}) {
        thickLine(223, 610, 223 + side * 185, 425, 3, white);
        thickLine(223, 338, 223 + side * 136, 474, 2, white);
      }
      frame.fillCircle(223, 610, 38, dirt);
      frame.fillRect(213, 600, 20, 14, white);
      frame.fillTriangle(213, 614, 233, 614, 223, 624, white);
      frame.fillCircle(223, 470, 77, silver);
      frame.fillCircle(223, 470, 73, navy);
      frame.fillTriangle(223, 400, 206, 470, 223, 540, white);
      frame.fillTriangle(223, 400, 240, 470, 223, 540, lime);
      frame.fillRect(115, 448, 216, 44, navy);
      label(223, 470, 4, "MARINERS", white);
    } else {
      frame.fillScreen(navy);
      for (int i = 0; i < 10; i++) {
        int y = screenY(160 + 51 * i);
        frame.fillRect(44, y, 359, 47, i % 2 ? color(9, 68, 66) : color(17, 92, 78));
        frame.drawFastHLine(44, y, 359, silver);
        if (i) {
          char yard[8];
          snprintf(yard, sizeof(yard), "%d", (i < 5 ? i : 10 - i) * 10);
          for (int x : {62, 383})
            label(x, y, 2, yard, silver);
        }
        for (int n = 1; n < 5; n++)
          for (int x : {81, 182, 255, 357})
            frame.drawFastHLine(x, y + 9 * n, 7, silver);
      }
      for (int x : {44, 402})
        frame.drawFastVLine(x, 198, 459, white);
      for (int y : {192, 662})
        frame.fillRect(44, y, 359, 3, lime);
      label(223, 123, 2, "SEATTLE", lime);
      label(223, 163, 5, "12", white);
      label(223, 523, 4, "SEAHAWKS", white);
    }
    rails(full);
  }
  void rails(Box patch) {
    for (int idx = 0; idx < game.railCount(); idx++) {
      const auto &s = game.rail(idx);
      int x = screenX(s.a.x), y = screenY(s.a.y), u = screenX(s.b.x), v = screenY(s.b.y),
          r = s.r * scale;
      int margin = r + 10;
      Box bounds{(x < u ? x : u) - margin, (y < v ? y : v) - margin,
                 (x < u ? u - x : x - u) + 2 * margin + 1,
                 (y < v ? v - y : y - v) + 2 * margin + 1};
      if (!bounds.hits(patch))
        continue;
      if (x == u && y == v) {
        frame.fillCircle(x, y, r, silver);
        frame.fillCircle(x, y, r - 2, navy);
        label(x, y, 1, "50", lime);
      } else {
        thickLine(x, y, u, v, r * 2, s.kind ? lime : silver);
        frame.fillCircle(x, y, r, s.kind ? lime : silver);
        frame.fillCircle(u, v, r, s.kind ? lime : silver);
      }
    }
  }
  // Recompose from the untouched field, in layer order. A clip can intersect
  // more than one actor. Never restore or erase on the live scanout buffer.
  void overlay(Box area, const Crowd *sections) {
    frame.setClipRect(area.x, area.y, area.w, area.h);
    bool underRail = false;
    if (game.board == 2 && area.hits({143, 511, 162, 45})) {
      char drive[26];
      snprintf(drive, sizeof(drive), "DRIVE %d/100", game.yards);
      frame.fillRect(145, 513, 156, 40, navy);
      label(223, 525, 2, game.touchdownTicks ? "TD +700" : drive, white);
      for (int k = 0; k < 10; k++)
        frame.fillRect(149 + k * 15, 539, 12, 9,
                       game.touchdownTicks || k * 10 < game.yards ? color(255, 206, 118)
                                                                  : color(113, 74, 90));
    }
    if (game.board == 1) {
      for (int i = 0; i < 3; i++) {
        if (!area.hits(disk(359 - i * 136, i == 1 ? 338 : 474, 13)))
          continue;
        int x = 359 - i * 136, y = i == 1 ? 338 : 474;
        underRail = true;
        auto bag = (game.runners & (1 << i)) ? color(255, 211, 87) : white;
        frame.fillTriangle(x - 11, y, x + 11, y, x, y - 11, bag);
        frame.fillTriangle(x - 11, y, x + 11, y, x, y + 11, bag);
      }
      if (area.hits({149, 196, 149, 34})) {
        char runs[24];
        snprintf(runs, sizeof(runs), "RUNS %d", game.runs);
        frame.fillRect(170, 201, 106, 27, navy);
        label(223, 215, 2, runs, white);
      }
    }
    if (!game.board && area.hits({100, 381, 248, 27})) {
      underRail = true;
      label(223, 394, 2, game.touchdownTicks ? "TOUCHDOWN +600" : "LIGHT ALL 3  +600",
            game.touchdownTicks ? lime : white);
    }
    // The Seahawks bonus text and Mariners bases tuck under the guides in v11.
    if (underRail)
      rails(area);
    for (int i = 0; i < game.targetCount(); i++) {
      if (!area.hits(targetBox(game, i)))
        continue;
      int x = screenX(game.target(i).x), y = screenY(game.target(i).y), r = game.radius() * scale;
      frame.fillCircle(x, y, r, game.cooldown[i] > 0 ? white : lime);
      bool lit = !game.board && ((game.lights & (1 << i)) || game.touchdownTicks);
      frame.fillCircle(x, y, r - 4, lit ? lime : navy);
      if (game.board == 2) {
        char points[8];
        snprintf(points, sizeof(points), "+%d", gains[i]);
        label(x, y - 4, 2, points, white);
        label(x, y + 10, 1, "YDS", white);
      } else
        label(x, y, 2, game.board ? hitNames[bases[i]] : "100", lit ? navy : white);
    }
    for (int i = 0; i < 2; i++) {
      if (!area.hits(batBox(i)))
        continue;
      auto a = game.pivot(i), b = game.tip(i);
      int x = screenX(a.x), y = screenY(a.y), u = screenX(b.x), v = screenY(b.y),
          r = flipperRadius * scale;
      thickLine(x, y, u, v, 2 * r, lime);
      frame.fillCircle(x, y, r, lime);
      frame.fillCircle(u, v, r, lime);
      thickLine(x, y, u, v, r, white);
    }
    if (area.hits(ball(game))) {
      int x = screenX(game.p.x), y = screenY(game.p.y);
      frame.fillCircle(x, y, ballRadius * scale, game.board == 1 ? white : silver);
      if (game.board == 1) {
        for (int side : {-1, 1})
          thickLine(x + 4 * side, y - 6, x + 4 * side, y + 6, 2, color(170, 23, 35));
      } else
        frame.fillCircle(x - 3, y - 3, 4, white);
    }
    for (int part = 0; part < 4; part++) {
      Box z = seating[part];
      if (!area.hits(z))
        continue;
      spectators(sections[part], game.board, [&](int x, int y, int w, int h, int ink) {
        // Each section owns a disjoint set of pixels, including boundary fans.
        if (!z.hits({x, y, w, h}))
          return;
        int right = x + w, bottom = y + h;
        if (x < z.x)
          x = z.x;
        if (y < z.y)
          y = z.y;
        if (right > z.x + z.w)
          right = z.x + z.w;
        if (bottom > z.y + z.h)
          bottom = z.y + z.h;
        if (area.hits({x, y, right - x, bottom - y}))
          frame.fillRect(x, y, right - x, bottom - y, color(ink >> 16, ink >> 8, ink));
      });
    }
    char buf[64];
    if (area.hits({0, 0, 480, 54})) {
      frame.fillRect(0, 0, 480, 54, navy);

      snprintf(buf, sizeof(buf), "SCORE %06d    BALLS %d", game.score, game.lives);
      label(174, 27, 2, buf, white);
    }
    if (game.state < Over && area.hits({277, 761, 160, 27})) {
      snprintf(buf, sizeof(buf), "BEST %d", game.best);
      label(358, 778, 1, buf, white);
    }
    if (game.state >= Over && area.hits(panelArea)) {
      frame.fillRect(0, 225, 480, 408, lime);
      frame.fillRect(0, 229, 480, 400, navy);
      label(240, 268, 3, game.board == 2 ? "WASHINGTON STATE" : "S E A T T L E", lime);
      const char *titles[] = {
          "",          "",
          "GAME OVER", game.board == 2 ? "COUGARS" : game.board ? "MARINERS" : "SEAHAWKS",
          "PAUSED",    "SETTINGS"};
      label(240, 319, 7, titles[game.state], white);
      snprintf(buf, sizeof(buf), "SCORE %d", game.score);
      if (game.state != Settings) {
        label(240, 373, 2,
              game.state == Menu       ? "P I N B A L L"
              : game.state == Settings ? "GRAVITY"
                                       : buf,
              white);
        snprintf(buf, sizeof(buf), "BEST %d  /  GRAVITY %s", game.best, levels[game.gravityIndex]);
        label(240, 416, 2, buf, lime);
      }
    }
    if (game.state == Playing && game.saveTicks > 0 && area.hits({28, 764, 149, 30})) {
      snprintf(buf, sizeof(buf), "BALL SAVE %ds", (game.saveTicks + 239) / 240);
      frame.fillRect(30, 765, 144, 27, navy);
      label(102, 778, 2, buf, lime);
    }
    if (game.state == Ready && game.savedBall && area.hits({137, 635, 175, 35})) {
      frame.fillRect(139, 637, 170, 30, navy);
      label(224, 652, 2, "BALL SAVED", lime);
    }
    if (buttonMenu.open) {
      if (area.hits(panelArea)) {
        frame.fillRect(0, 225, 480, 410, lime);
        frame.fillRect(0, 229, 480, 402, navy);
        label(240, 265, 3, "SELECT BOARD", lime);
        const char *boards[] = {"SEAHAWKS", "MARINERS", "COUGARS"};
        for (int i = 0; i < 3; i++) {
          bool chosen = i == buttonMenu.selected;
          frame.fillRoundRect(55, 300 + i * 72, 370, 60, 8, chosen ? lime : blue);
          label(240, 330 + i * 72, 3, boards[i], chosen ? navy : white);
        }
        label(240, 548, 2, "LEFT / RIGHT: SELECT", white);
        label(240, 587, 2, "BOTH: START GAME", lime);
      }
    } else {
      if (game.state >= Over) {
        if (area.hits(panelArea)) {
          label(240, 490, 3, "PRESS BOTH BUTTONS", white);
          label(240, 540, 2, "TO SELECT A BOARD", lime);
        }
      } else if (game.state == Ready) {
        if (area.hits({100, 553, 280, 66})) {
          frame.fillRoundRect(105, 558, 270, 58, 8, navy);
          label(240, 580, 2, "TAP BOTH: LAUNCH", white);
          label(240, 603, 1, "HOLD BOTH: BOARD MENU", lime);
        }
      } else if (area.hits({0, 788, 480, 12})) {
        frame.fillRect(0, 788, 480, 12, navy);
        label(240, 794, 1, "HOLD BOTH: BOARD MENU", white);
      }
    }
    frame.clearClipRect();
  }
};

// Two PSRAM surfaces: a static board and a persistent composition surface.
// Only changed patches go from static -> composition -> live RGB memory.
struct Renderer {
  Scene previous;
  bool valid = false;
  Crowd sections[4] = {};
  int nextSection = 0;
  Damage dirty;
  template <class Surface> void draw(Surface &frame, uint16_t *base, const Scene &now) {
    Painter<Surface> painter(frame, now);
    auto pixels = static_cast<uint16_t *>(frame.getBuffer());
    dirty.count = 0;
    bool rebuild = !valid || now.g.board != previous.g.board;
    if (rebuild) {
      frame.clearClipRect();
      painter.background();
      memcpy(base, pixels, 480 * 800 * 2);
      dirty.add(full);
      for (auto &c : sections)
        c = now.g.fans;
    } else {
      dirty.compare(previous, now);
      // One group per render tick caps crowd load and produces a stadium wave.
      for (int i = 0; i < 4; i++) {
        int k = nextSection;
        nextSection = (nextSection + 1) % 4;
        if (pose(sections[k]) == pose(now.g.fans))
          continue;
        sections[k] = now.g.fans;
        dirty.add(seating[k]);
        break;
      }
    }
    for (int i = 0; i < dirty.count; i++) {
      Box a = dirty.list[i];
      if (!rebuild)
        for (int y = a.y; y < a.y + a.h; y++) {
          int idx = y * 480 + a.x;
          memcpy(pixels + idx, base + idx, a.w * 2);
        }
      painter.overlay(a, sections);
    }
    valid = true;
    previous = now;
  }
};
} // namespace cabinet
