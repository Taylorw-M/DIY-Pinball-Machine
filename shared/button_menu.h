#pragma once
#include "game.h"
namespace pinball {
// Called once per fixed physics tick. Separate from Game so existing physics
// tests, touch controls and game reset semantics remain unchanged.
struct ButtonMenu {
  bool open=false, locked=false;
  int selected=0, gesture=0, held=0;
  void clear(){open=false;locked=false;gesture=held=0;}
  void show(Game &g){open=true;selected=g.board;locked=true;}
  // Return true when physics should be paused for the board selector.
  bool update(Game &g,int mask){
    mask &= 3;
    if(locked){if(!mask){locked=false;gesture=held=0;}return open;}
    if(open){
      if(mask){gesture|=mask;if(mask==3 || gesture==3){
        g.records[g.board]=g.best;g.board=selected;g.best=g.records[selected];
        g.reset();g.act(Start);g.act(Launch);
        open=false;locked=true;gesture=held=0;return false;
      }}else if(gesture){selected=(selected+(gesture==1?2:1))%3;gesture=0;}
      return true;
    }
    if(g.state==Menu || g.state==Over || g.state==Settings || g.state==Paused){
      if(mask==3)show(g);
      return open;
    }
    if(mask==3){
      if(++held>=180){show(g);return true;}
    }else{
      if(held && g.state==Ready && mask==0)g.act(Launch);
      // Allow staggered release of a short chord in Ready.
      if(mask==0 || g.state!=Ready)held=0;
    }
    return false;
  }
};
}
