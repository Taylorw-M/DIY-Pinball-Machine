#include "../shared/button_menu.h"
using namespace pinball;
static Game g;
static ButtonMenu menu;
struct FanRect { unsigned xy,wh,ink; };
static FanRect crowdBuffer[4096];
extern "C" {
const FanRect *crowd(){
  int n=0;
  spectators(g.fans,g.board,[&](int x,int y,int w,int h,int ink){
    if(n<4095)crowdBuffer[n++]={unsigned(x|(y<<16)),unsigned(w|(h<<16)),unsigned(ink)};
  });
  crowdBuffer[n]={0,0,0};
  return crowdBuffer;
}
void reset() { g.reset(); menu.clear(); }
void buttons(int mask) { if(!menu.update(g,mask)) g.step(mask); }
void step(int mask) { g.step(mask); }
void tap(int x, int y) { if(!menu.open) g.tap(x, y); }
void restore(int hawks,int level,int board,int mariners,int cougars) {
  g.board=board>=0&&board<3?board:0;
  g.records[0]=hawks>=0?hawks:0;
  g.records[1]=mariners>=0?mariners:0;
  g.records[2]=cougars>=0?cougars:0;
  g.best=g.records[g.board];
  if (level >= 0 && level <= 2)
    g.gravityIndex = level;
}
float value(int i) {
  switch (i) {
  case 0:
    return g.p.x;
  case 1:
    return g.p.y;
  case 2:
    return g.tip(0).x;
  case 3:
    return g.tip(0).y;
  case 4:
    return g.tip(1).x;
  case 5:
    return g.tip(1).y;
  case 6:
    return g.score;
  case 7:
    return g.lives;
  case 8:
    return g.state;
  case 9:
    return g.takeEvents();
  case 10:
    return g.best;
  case 11:
    return g.gravityIndex;
  case 12:
    return dt;
  case 13:
    return ballRadius;
  case 14:
    return g.radius();
  case 15:
    return flipperRadius;
  case 16:
    return g.railCount();
  case 17:
    return screenX(0);
  case 18:
    return screenY(0);
  case 19:
    return scale;
  case 20:
    return sizeof(controls) / sizeof(*controls);
  case 21:
    return g.targetCount();
  case 23:return g.board;
  case 24:return g.runners;
  case 25:return g.runs;
  case 26:return g.lights;
  case 27:return g.touchdownTicks;
  case 28:return g.fans.reaction;
  case 29:return g.fans.clock;
  case 30:return g.saveTicks;
  case 31:return g.savedBall;
  case 32:return g.yards;
  case 33:return menu.open;
  case 34:return menu.selected;
  case 22:
    return toneCount;
  }
  return 0;
}
float geometry(int group, int i, int k) {
  if (group == 4)
    return k ? tones[i].ms : tones[i].hz;
  if (group == 0) {
    auto w = g.rail(i);
    float a[] = {w.a.x, w.a.y, w.b.x, w.b.y, w.r, float(w.kind)};
    return a[k];
  }
  if (group == 1) {
    if(k==3)return g.board==2?gains[i]:g.board?bases[i]:0;
    auto p = g.target(i);
    return k == 2 ? g.cooldown[i] : k ? p.y : p.x;
  }
  if (group == 2) {
    auto p = g.pivot(i);
    return k ? p.y : p.x;
  }
  auto b = controls[i];
  int a[] = {b.x, b.y, b.w, b.h,
             visible(g.state, b.action) ? int(b.action) : 0};
  return a[k];
}
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n) {
  for (__SIZE_TYPE__ i = 0; i < n; i++)
    ((char *)d)[i] = ((const char *)s)[i];
  return d;
}
void *memset(void *d, int c, __SIZE_TYPE__ n) {
  for (__SIZE_TYPE__ i = 0; i < n; i++)
    ((char *)d)[i] = c;
  return d;
}
}
