#include "../shared/game.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace pinball;
static void advance(Game &g, int mask, int ticks) {
  while(ticks--) g.step(mask);
}
static bool cradled(const Game &g,int i) {
  V offset=g.p-g.pivot(i);
  return g.lives==3 && offset.x*offset.x<64 && offset.y<-17 &&
         offset.y>-25 && len(g.v)<10;
}
int main(){
  Game table;
  float gap=table.tip(1).x-table.tip(0).x-2*flipperRadius;
  assert(gap>33 && gap<35);
  int passes=0,catches=0,shots=0;
  for(int board:{0,1,2})for(int gravity:{0,1,2})for(int i:{0,1}){
    int own=1<<i,other=3^own;
    Game g;
    g.board=board;
    g.gravityIndex=gravity;
    g.act(Start);g.act(Launch);
    Game miss=g;miss.saveTicks=0; // Test an unprotected center drain.
    miss.p={231,650};miss.v={0,280};
    advance(miss,3,240);assert(miss.lives==2);
    for(int x:{152,171,188})for(int speed:{200,400,600}){
      Game incoming=g;
      incoming.p={float(i?462-x:x),500};incoming.v={0,float(speed)};
      advance(incoming,own,480);
      assert(cradled(incoming,i));
      advance(incoming,own,960);
      assert(cradled(incoming,i));
      ++catches;
    }
    g.p={float(i?291:171),570};g.v={0,400};
    advance(g,own,500);assert(cradled(g,i));
    for(int delay:{12,24,36,48,60,72,84})for(int tap:{1,8,14,20,24,26}){
      Game p=g;
      advance(p,other,delay);
      advance(p,3,tap);
      advance(p,other,540);
      assert(cradled(p,1-i));
      assert(p.score==0);
      ++passes;
    }
    advance(g,0,120);
    float peak=800;
    for(int j=0;j<300;j++){
      g.step(own);
      if(g.p.y<peak)peak=g.p.y;
    }
    assert(peak<550);++shots;
  }
  printf("PASS: %.1f gap, %d catches, %d passes, %d shots\n",gap,catches,passes,shots);
}
