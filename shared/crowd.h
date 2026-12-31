#pragma once
namespace pinball {
// Signed reaction time in 240 Hz ticks. A drain takes priority over points.
struct Crowd {
  int reaction=0, clock=0;
  void tick(){
    clock=(clock+1)%2880;
    reaction += (reaction<0)-(reaction>0);
  }
  void cheer(){reaction=240;}
  void groan(){reaction=-432;}
};

// Pixel art in logical display coordinates. The caller supplies the rectangle
// renderer so neither adapter needs to store a full-screen crowd bitmap.
template<class Rect> void spectators(const Crowd &fans,int board, Rect rect){
  const int accent=board==2?0xff5975:board?0x3adbbd:0x91e942;
  const int dark=board==2?0x71082b:board?0x055956:0x28547c;
  const int ice=0xdceaf0, blue=board==2?0xb51b46:board?0x0a948c:0x4388b9;
  const int faces[]={0xe5a777,0xb5714e,0xf6cb9e,0x955a3c,0xd59461};
  const bool happy=fans.reaction>0,sad=fans.reaction<0;
  // Local +x is always toward the field. The heads, brims, shoulders and
  // hands turn toward the arc above midfield and toward the bats below it.
  auto fan=[&](int side,int x,int y,int seed){
    unsigned id=(unsigned(seed)*2654435769u)>>16;
    int skin=faces[id%5],shirt=id%4==0?accent:id%4==1?ice:blue;
    int trim=shirt==accent?ice:accent;
    int crown=(id/11)%3==0?blue:board==2?0x68142b:0x193b58;
    int phase=(fans.clock/12+seed*3)%8;
    int jump=happy?(phase<4?phase:7-phase):0;
    int fold=sad?(fans.reaction<-400?(432+fans.reaction)/8:4):0;
    int angle=y<150?1:y>716?-1:0;
    int turn=angle?0:y<242?1:y>626?-1:0;
    if(sad){shirt=0x3d5c74;trim=0x8096a6;crown=0x274057;}
    auto box=[&](int u,int v,int w,int h,int color){
      if(angle){
        // Rotate the center of each block 45 degrees around its seat.
        int cx=2*u+w,cy=2*v+h;
        int nx=(cx-angle*cy)*7,ny=(cy+angle*cx)*7;
        if(w>h+3 || h>w+3){
          // A diagonal band is made of overlapping square steps.
          int size=w<h?w:h, length=w>h?w:h;
          for(int j=0;j<length-size+2;j+=2){
            int delta=2*j+size-length;
            int px=(nx+7*(w>h?delta:-angle*delta)+400)/20-20-size/2;
            int py=(ny+7*(w>h?angle*delta:delta)+400)/20-20-size/2;
            rect(side?480-x-px-size:x+px,y+py,size,size,color);
          }
          return;
        }
        u=(nx+400)/20-20-w/2;
        v=(ny+400)/20-20-h/2;
      }
      rect(side?480-x-u-w:x+u,y+v,w,h,color);
    };
    // Tier shadows, seat backs and the two legs projecting toward the rail.
    box(-10,-8,16,18,0x03111e);
    box(-10,-7,4,14,0x24425a);
    if(!angle)box(-10,-6,1,12,0x476277);
    for(int s=-1;s<=1;s+=2){
      box(0,s*3+turn-2,7,4,0x223b56);
      box(6-s*turn,s*3+turn*2-1,3,3,sad?0x587084:0x91aabc);
    }
    int b=1-jump+fold/2;
    box(-7,b-5,9,11,sad?0x263e53:dark);
    box(-6,b-6,10,11,shirt);
    box(-5,b-4,2,7,trim);
    for(int s=-1;s<=1;s+=2){
      int a=-2-s*turn, k=b+5*s;
      box(a-2,k-2,6,4,shirt);
      box(a-1,k-2,2,4,trim);
      if(happy){
        int lift=(phase+s*2+8)%8<4?2:0;
        box(a+1,k+(s<0?-4:0),4,4,shirt);
        box(a+3,k+3*s-2-lift,5,3,skin);
        box(a+6,k+3*s-3-lift,3,4,skin);
      }else if(sad){
        box(a+2,k-1,5,3,skin);
      }else{
        box(a+2,k-1,5,2,skin);
        box(a+5,k-1+turn,2,3,skin);
      }
    }
    // Foreshortened cap, with the bill pointing at the ball.
    int h=1+fold/2, t=turn-2-jump+fold;
    box(h-4,t-3,10,8,0x071725);
    box(h+2,t-3+turn,4,7,skin);
    box(h-4,t-4,8,8,crown);
    box(h-3,t-5,6,10,crown);
    box(h-5,t-3,10,6,crown);
    box(h-3,t-4,5,2,sad?0x425971:0x5485a2);
    box(h-1,t-1,2,2,sad?0x5e788b:ice);
    int brim=sad?0x637b8b:accent;
    box(h+3,t-3+turn,3,6,brim);
    box(h+5,t-2+turn*2,3,4,brim);
    if(sad){
      box(h-2,t-6,5,2,skin);
      box(h-2,t+4,5,2,skin);
    }
  };
  for(int side=0;side<2;side++)for(int row=0;row<28;row++){
    int y=73+26*row;
    fan(side,13,y,row+side*113);
    if(y>=260)continue;
    for(int col=1;col<=5;col++){
      int x=13+col*22;
      if((240-x)*(240-x)+(272-y)*(272-y)<232*232)break;
      fan(side,x,y,row+col*37+side*113);
    }
  }
}
}
