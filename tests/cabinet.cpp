#include "../crowpanel/src/controls.h"
#include <cassert>
#include <cstdio>
using namespace cabinet;
int main() {
  Timer t;
  t.last = 0xffff0000u;
  int steps = 0;
  for (unsigned i = 0; i < 1000; ++i) {
    assert(t.advance(t.last + 1000) == 0);
    while (t.tick())
      ++steps;
  }
  assert(steps == 240);
  assert(t.advance(t.last + 359600) == 109600);
  while (t.tick())
    ++steps;
  assert(steps == 300);
  Input in;
  auto line = [&](const char *s, unsigned ms) {
    while (*s)
      in.receive(*s++, ms);
    return in.receive('\n', ms);
  };
  line("B,1\r", 100);
  line("B,0", 101);
  assert(in.sample(102) == 1 && in.sample(106) == 0);
  line("B,3", 150);
  assert(in.sample(155) == 3);
  line("B,4", 200);
  line("B,11", 260);
  line("B,1xxxxxxxxxxxxxxxxxxxxxxxxxx", 300);
  assert(in.sample(400) == 3 && in.sample(401) == 0);
  line("a", 500);
  line("B,2", 501);
  assert(in.sample(502) == 3 && in.sample(575) == 2);
  line("h", 900);
  assert(in.sample(1700) == 3 && in.sample(1800) == 0);
  line("2", 2000);
  assert(in.sample(4000) == 2);
  line("0", 4010);
  assert(in.sample(4011) == 0);
  assert(line("g", 4100) == 'g');
  line("a", 0u - 75u);
  assert(in.sample(0u - 1u) == 1 && in.sample(0) == 0);
  static uint16_t src[480 * 800], dst[480 * 800];
  for (int i = 0; i < 480 * 800; i++)
    src[i] = i * 37 + 97;
  Transpose block;
  Box patch{443, 661, 37, 139};
  block.copy(patch, src, dst, true, [](int x, int y, int w, int h) {
    assert(x == 0 && y >= 443 && w == 139 && y + h <= 480);
  });
  for (int x = 0; x < 480; x++)
    for (int y = 0; y < 800; y++)
      assert(dst[x * 800 + 799 - y] ==
             (x >= 443 && y >= 661 ? __builtin_bswap16(src[y * 480 + x]) : 0));
  puts("PASS timing, watchdog, serial input and swapped edge tiles");
}
