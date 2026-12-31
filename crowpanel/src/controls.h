#pragma once
#include "regions.h"
namespace cabinet {
// Serial commands are complete lines. Only valid B frames refresh the watchdog.
struct Input {
  int physical = 0, pending = 0, keys = 0;
  uint32_t last = 0, release = 0;
  char line[20] = {};
  unsigned n = 0;
  bool overflow = false, timed = false;
  char receive(char c, uint32_t ms) {
    if (c == '\r')
      return 0;
    if (c != '\n') {
      if (n < sizeof(line))
        line[n++] = c;
      else
        overflow = true;
      return 0;
    }
    char key = 0;
    if (!overflow && n == 3 && line[0] == 'B' && line[1] == ',' && line[2] >= '0' &&
        line[2] <= '3') {
      int next = line[2] - '0';
      pending |= next & ~physical;
      physical = next;
      last = ms;
    } else if (!overflow && n == 1)
      key = line[0];
    n = 0;
    overflow = false;
    switch (key) {
    case 'a':
    case 'l':
    case 'd':
    case 'r':
    case 'b':
    case ' ':
    case 'h':
      keys = (key == 'a' || key == 'l') ? 1 : (key == 'd' || key == 'r') ? 2 : 3;
      timed = true;
      release = ms + (key == 'h' ? 900 : 75);
      pending |= keys;
      return 0;
    case '0':
    case '1':
    case '2':
    case '3':
      keys = key - '0';
      timed = false;
      pending |= keys;
      return 0;
    default:
      return key;
    }
  }
  int sample(uint32_t ms) {
    if (ms - last > 250)
      physical = 0;
    if (timed && int32_t(ms - release) >= 0) {
      keys = 0;
      timed = false;
    }
    int bits = physical | keys | pending;
    pending = 0;
    return bits;
  }
};
struct Timer {
  uint32_t last = 0, phase = 0;
  uint32_t advance(uint32_t now) {
    uint32_t elapsed = now - last;
    last = now;
    // Keep the specified 250 ms overload guard, at most 60 ticks per pass.
    uint32_t lost = elapsed > 250000 ? elapsed - 250000 : 0;
    phase += (elapsed - lost) * 240;
    return lost;
  }
  bool tick() {
    if (phase < 1000000)
      return false;
    phase -= 1000000;
    return true;
  }
};
} // namespace cabinet
