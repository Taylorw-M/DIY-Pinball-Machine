#include "../shared/game.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace pinball;

// Check the actual collision capsules. Connected rails are a single boundary,
// so compare only separate obstacles and the two sides of each intended lane.
static float separation(V p, Segment s) {
  V ab=s.b-s.a;
  float t=clamp(dot(p-s.a,ab)/(dot(ab,ab)+.000001f),0,1);
  return len(p-(s.a+ab*t))-s.r;
}
static float gap(Segment a, Segment b){
  float d=1000;
  for(float v:{separation(a.a,b)-a.r,separation(a.b,b)-a.r,
               separation(b.a,a)-b.r,separation(b.b,a)-b.r})if(v<d)d=v;
  return d;
}
int main(){
 int trials=0;
 for(int board:{0,1,2}){
  Game g;g.board=board;
  const float clearance=2*ballRadius+6;
  for(int i=0;i<g.targetCount();i++){
   Segment target={g.target(i),g.target(i),g.radius(),0};
   for(int j=0;j<g.railCount();j++)assert(gap(target,g.rail(j))>=clearance);
   for(int j=0;j<i;j++)assert(len(g.target(i)-g.target(j))-2*g.radius()>=clearance);
  }
  for(int side:{0,1}){
   Segment wall=g.rail(side?50:0);
   if(board)assert(gap(wall,g.rail(111+side))>=32);
   assert(gap(wall,g.rail((board?113:117)+side))>=32);
   for(int j=101+2*side;j<103+2*side;j++){
    assert(gap(wall,g.rail(j))>=clearance);
    for(int k=105+3*side;k<108+3*side;k++)
     assert(gap(g.rail(j),g.rail(k))>=clearance);
   }
   for(int gravity:{0,1,2})for(int y:{289,411,540})for(int x:{34,36,39,42,45,49,53,55,57,61,62,63})
     for(int vx:{-25,0,25})for(int vy:{0,90,330}){
       if(!board&&y==289)continue; // Seahawks upper deflector joins the wall.
       Game roll;roll.board=board;roll.gravityIndex=gravity;
       roll.act(Start);roll.act(Launch);
       roll.p={float(side?462-x:x),float(y)};
       roll.v={float(side?-vx:vx),float(vy)};
       for(int t=0;t<240*20&&roll.p.y<690;t++){
         roll.step(0);
         assert(roll.slow<340);
       }
       if(roll.p.y<690){
         printf("blocked %d %d %d %d %d %d %d at %.1f %.1f\n",board,side,gravity,y,x,vx,vy,roll.p.x,roll.p.y);
         return 1;
       }
       ++trials;
     }
  }
 }
 printf("PASS: clearance and %d side-lane rolls\n",trials);
}
