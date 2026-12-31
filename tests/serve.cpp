#include "../shared/game.h"
#include <cassert>
#include <cstdio>
using namespace pinball;
int main(){
 for(int board=0;board<3;board++){
  Game g;g.board=board;g.act(Start);g.act(Launch);
  g.p=g.target(0)-V{0,g.radius()+11};g.v={0,500};g.step(0);
  assert(g.score>0&&g.fans.reaction>0);
  g.act(Pause);int time=g.saveTicks;
  for(int i=0;i<300;i++)g.step(0);
  assert(g.fans.reaction==240&&g.saveTicks==time);
  g.act(Resume);g.takeEvents();
  g.p={230,840};g.step(0);
  if(board){
    assert(g.lives==3&&g.savedBall&&g.state==Ready&&!(g.takeEvents()&Drain));
    g.act(Launch);assert(g.saveTicks==0);
    g.p={230,840};g.step(0);
  }
  assert(g.lives==2&&g.fans.reaction<0&&(g.takeEvents()&Drain));
  for(int i=0;i<450;i++)g.step(0);
  assert(!g.fans.reaction);
 }
 for(int board=1;board<3;board++)for(int d=0;d<3;d++)for(int lives=3;lives>0;lives--)for(int retry=0;retry<2;retry++){
   Game g;g.gravityIndex=d;g.board=board;g.act(Start);g.lives=lives;g.act(Launch);
   float launch=g.v.y;
   if(retry){
     g.p={231,840};g.step(0);g.act(Launch);assert(g.v.y!=launch);
   }
   Game held=g;
   int ticks=0;
   while(ticks<10000&&g.state==Playing){g.step(0);ticks++;}
   assert(g.lives==lives-1&&ticks>1200&&ticks<10000);
   for(int i=0;i<3000;i++)held.step(3);
   assert(held.state==Playing&&len(held.v)<12&&
     (len(held.p-held.pivot(0))<25||len(held.p-held.pivot(1))<25));
 }
 puts("PASS: score and loss reactions, pause, saves, 36 catchable serves");
}
