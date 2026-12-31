#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#include "../shared/game.h"
#include <cstdio>
using namespace pinball;
int main() {
#ifdef _WIN32
  _setmode(_fileno(stdout), _O_BINARY);
#endif
  for(int board=0;board<3;board++)for (int d = 0; d < 3; d++) {
    Game g;g.board=board;
    g.gravityIndex = d;
    g.act(Start);
    for (int i = 0; i < 12000; i++) {
      if (g.state == Over)
        g.act(Start);
      if (g.state == Ready)
        g.act(Launch);
      int mask = i < 2500 ? 0 : ((i / 53) % 4);
      g.step(mask);
      float row[] = {g.p.x,          g.p.y,
                     g.tip(0).x,     g.tip(0).y,
                     g.tip(1).x,     g.tip(1).y,
                     float(g.score), float(g.lives),
                     float(g.state), float(g.takeEvents()),
                     float(g.best),  float(d),float(g.board),float(g.runners),float(g.runs),float(g.lights),float(g.touchdownTicks),float(g.fans.reaction),float(g.fans.clock),float(g.saveTicks),float(g.savedBall),float(g.yards)};
      fwrite(row, sizeof(row), 1, stdout);
    }
  }
}
