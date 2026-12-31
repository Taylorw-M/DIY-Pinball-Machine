#include "../shared/crowd.h"
#include <cassert>
#include <cstdio>
using namespace pinball;
int main(){
 int peak=0;
 for(int board=0;board<3;board++)for(int pose=-5;pose<=8;pose++){
  Crowd fans;
  fans.clock=pose>0?(pose-1)*12:0;
  fans.reaction=pose<0?-432+(-pose-1)*8:pose;
  int count=0;
  spectators(fans,board,[&](int x,int y,int w,int h,int){
    assert(x>=0 && x+w<=480 && y>=54 && y+h<=800 && w>0 && h>0);
    count++;
  });
  if(count>peak)peak=count;
 }
 printf("Peak %d rectangles\n",peak);
 assert(peak<4096);
}
