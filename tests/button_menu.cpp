#include "../shared/button_menu.h"
#include <cassert>
#include <cstdio>
using namespace pinball;
int main(){Game g; ButtonMenu m;
assert(m.update(g,3)&&m.open);for(int i=0;i<300;i++)assert(m.update(g,3));
m.update(g,0);m.update(g,2);m.update(g,2);m.update(g,0);assert(m.selected==1);
m.update(g,1);m.update(g,0);assert(m.selected==0);m.update(g,1);m.update(g,0);assert(m.selected==2);
m.update(g,1);m.update(g,3);assert(!m.open&&g.board==2&&g.state==Playing);m.update(g,3);m.update(g,0);
for(int i=0;i<179;i++)assert(!m.update(g,3));assert(m.update(g,3)&&m.open);
m.update(g,0);m.update(g,2);m.update(g,0);m.update(g,3);assert(g.board==0&&g.state==Playing);m.update(g,0);
g.state=Ready;for(int i=0;i<10;i++)m.update(g,3);m.update(g,1);m.update(g,0);assert(g.state==Playing);
puts("PASS: menu, selection, wrap, confirm, held chord, relaunch");}
