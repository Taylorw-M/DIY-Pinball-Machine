#include "../shared/game.h"
#include <cassert>
#include <cstdio>
using namespace pinball;
int main() {
  Game c;c.board=2;c.act(Start);c.act(Launch);
  for(int i=0;i<4;i++){c.p=c.target(i)-V{0,c.radius()+1+ballRadius};c.v={0,500};c.step(0);}
  assert(c.yards==0&&c.score==1200&&c.touchdownTicks>0);
  c.reset();c.act(Options);for(int i=0;i<3;i++)c.act(Board);assert(c.board==2&&c.best==1200);
  Game h; h.football(0);h.football(0);h.football(1);assert(h.score==300&&h.lights==3);h.football(2);assert(!h.lights&&h.score==1000&&h.touchdownTicks);
  Game m; m.best=77;m.act(Options);m.tap(200,405);m.act(Back);assert(m.board==1&&m.best==0);
  m.act(Start);m.baseball(1);m.baseball(2);assert(m.runners==6);m.baseball(4);assert(m.runs==3&&m.runners==0&&m.score==2200);
  m.baseball(3);m.baseball(0);assert(!m.runners&&m.lives==3);
  m.reset();m.act(Options);m.act(Board);assert(m.board==2);m.act(Board);assert(m.board==0&&m.best==77);
  for(int d=0;d<3;d++){Game f;f.board=1;f.gravityIndex=d;f.act(Start);for(int n=2;n>=0;n--){f.act(Launch);for(int t=0;t<10000&&f.state==Playing;t++)f.step(0);assert(f.lives==n);}assert(f.state==Over&&f.score>0);}
  for (int d = 0; d < 3; d++) {
    Game g;
    assert(g.state == Menu);
    g.step(3);
    assert(g.state == Menu);
    g.tap(200, 550);
    assert(g.state == Settings);
    while (g.gravityIndex != d)
      g.tap(200, 490);
    g.tap(200, 550);
    assert(g.state == Menu);
    g.tap(200, 490);
    assert(g.state == Ready);
    for (int life = 3; life > 0; life--) {
      for (int i = 0; i < 36; i++)
        g.step(3);
      assert(g.flip[0] == 1 && g.flip[1] == 1 && g.state == Ready);
      g.tap(210, 592);
      assert(g.state == Playing && g.takeEvents() == Fired);
      g.step(0);
      g.tap(390, 20);
      assert(g.state == Paused);
      V p = g.p;
      for (int i = 0; i < 200; i++)
        g.step(3);
      assert(g.p.x == p.x && g.p.y == p.y);
      g.tap(200, 490);
      assert(g.state == Playing);
      bool loop = false;
      for (int i = 0; i < 360 * 45 && g.state == Playing; i++) {
        g.step(0);
        if (g.p.x < 250 && g.p.y < 150)
          loop = true;
      }
      assert(loop && g.lives == life - 1 && (g.takeEvents() & Drain));
    }
    assert(g.state == Over && g.score > 0 && g.best == g.score);
    g.step(3);
    assert(g.state == Over);
    g.tap(240, 480);
    assert(g.state == Ready && g.lives == 3 && g.best > 0 && g.score == 0);
    g.act(Launch);
    g.p = {155, 199};
    g.v = {0, 500};
    g.step(0);
    assert(g.score == 100 && g.v.y < 0 && (g.takeEvents() & TargetHit));
    g.act(Pause);
    g.act(Home);
    assert(g.state == Menu && g.gravityIndex == d);
  }
  puts("PASS: controls, flippers, pause, 9 launches, drains, replay, high "
       "score, bumper");
}
