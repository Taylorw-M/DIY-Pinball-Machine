#pragma once
#include "audio.h"
#include "crowd.h"
#include "ui.h"
namespace pinball {
struct V {
  float x, y;
  V operator+(V b) const { return {x + b.x, y + b.y}; }
  V operator-(V b) const { return {x - b.x, y - b.y}; }
  V operator*(float s) const { return {x * s, y * s}; }
};
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y; }
inline float len(V a) { return __builtin_sqrtf(dot(a, a)); }
inline float clamp(float x, float a, float b) {
  return x < a ? a : x > b ? b : x;
}
inline V unit(V a) {
  float l = len(a);
  return l > 0.0001f ? a * (1 / l) : V{0, -1};
}
struct Segment {
  V a, b;
  float r;
  int kind;
};
constexpr V bumpers[] = {{155, 240}, {307, 240}, {231, 317}};
constexpr Segment walls[] = {
#include "rails.inc"
};
constexpr int wallCount = sizeof(walls) / sizeof(*walls);
constexpr float ballRadius = 10, bumperRadius = 30, flipperRadius = 10, flipperLength = 70,
                dt = 1.f / 240;
constexpr V spawn = {463, 755};
// The first 111 segments form the common orbit, cabinet and flipper guides.
constexpr Segment diamondRails[] = {
  {{62,322},{93,386},5,0},{{400,322},{369,386},5,0},
  {{62,461},{93,515},6,1},{{400,461},{369,515},6,1},
  {{231,211},{231,264},5,1}
};
// Pullman: staggered yardage bumpers and two crossing shot lanes.
constexpr Segment cougarRails[]={
  {{62,318},{104,371},5,1},{{400,298},{344,331},5,1},
  {{62,455},{136,511},6,1},{{400,474},{340,521},6,1},
  {{217,113},{250,179},6,2},{{92,213},{112,267},6,2},
  {{364,149},{383,195},6,2},{{277,296},{251,349},6,2}
};
constexpr V cougarTargets[]={{148,166},{312,219},{190,305},{353,411}};
constexpr int gains[]={40,30,20,10};
constexpr V fieldTargets[]={{139,147},{231,103},{323,147},{80,245},{170,231},{292,231},{382,245},{139,341},{323,341}};
constexpr int bases[]={2,4,3,1,0,0,1,1,2};
constexpr const char *hitNames[]={"OUT","1B","2B","3B","HR"};
struct Game {
  Crowd fans;
  int saveTicks=0;
  bool savedBall=false;
  // Each row is a gravity setting. Both the initial serve and replacement
  // are tested for a playable approach to the flippers.
  float serveSpeed() const {
    constexpr int baseballServe[3][3]={
      {1205,1201,1237},{1104,1117,1164},{1101,1117,1208}
    };
    constexpr int cougarServe[3][3]={{1216,1214,1179},{1225,1196,1156},{1134,1112,1079}};
    if(board==2)return cougarServe[gravityIndex][(3-lives+int(savedBall))%3];
    constexpr int footballServe[]={1228,1234,1242};
    return board?baseballServe[gravityIndex][(3-lives+int(savedBall))%3]:footballServe[3-lives];
  }
  int lights=0, touchdownTicks=0;
  void football(int index){
    score+=100;
    lights |= 1<<index;
    if(lights==7){score+=600; lights=0; touchdownTicks=300;}
  }
  int board=0,records[3]={},runners=0,runs=0,yards=0;
  void driveYards(int i){
    yards+=gains[i];
    score+=gains[i]*5;
    if(yards>=100){
      score+=700;
      yards=0;
      touchdownTicks=360;
    }
  }
  int railCount() const {return board==2?111+sizeof(cougarRails)/sizeof(*cougarRails):board?111+sizeof(diamondRails)/sizeof(*diamondRails):wallCount;}
  const Segment &rail(int i) const {return board && i>=111?(board==2?cougarRails[i-111]:diamondRails[i-111]):walls[i];}
  int targetCount() const {return board==2?4:board?9:3;}
  V target(int i) const {return board==2?cougarTargets[i]:board?fieldTargets[i]:bumpers[i];}
  float radius() const {return board==2?26.f:board?23.f:bumperRadius;}
  void baseball(int advance){
    if(!advance){runners=0;return;}
    // Bit zero is first base. Advance the batter and all occupied bases.
    int moved=(runners<<advance)|(1<<(advance-1));
    runners=moved&7;
    score+=advance*100;
    for(int home=moved>>3;home;home>>=1)if(home&1){++runs;score+=500;}
  }
  V p = spawn, v{0, 0};
  float flip[2] = {}, oldFlip[2] = {}, cooldown[9] = {},
        railTimer[wallCount] = {};
  int score = 0, lives = 3, state = Menu, events = 0, best = 0, gravityIndex = 1,
      previous = Menu, slow = 0;
  V pivot(int i) const { return {i ? 321.f : 141.f, 718}; }
  V tip(int i, float f) const {
    V d = unit({i ? -1.f : 1.f, 0.48f - 1.08f * f});
    return pivot(i) + d * flipperLength;
  }
  V tip(int i) const { return tip(i, flip[i]); }
  void reset() {
    int b = best, d = gravityIndex, field=board;
    int saved[3]={records[0],records[1],records[2]};
    *this = Game{};
    board=field;best=b;
    for(int i=0;i<3;i++)records[i]=saved[i];
    gravityIndex = d;
  }
  void act(Action a) {
    if (!visible(state, a))
      return;
    switch (a) {
    case Start:
      reset();
      state = Ready;
      break;
    case Home:
      reset();
      break;
    case Pause:
    case Options:
      previous = state;
      state = a == Pause ? Paused : Settings;
      break;
    case Back:
    case Resume:
      state = previous;
      break;
    case Board:{
      records[board]=best; board=(board+1)%3; best=records[board];
      previous=Menu;
      break;
    }
    case Gravity:
      gravityIndex = (gravityIndex + 1) % 3;
      break;
    case Launch:
      state = Playing;
      saveTicks=board&&!savedBall ? 5*240 : 0;
      v = {0,-serveSpeed()};
      events |= Fired;
      break;
    default:
      break;
    }
  }
  void tap(int x, int y) { act(at(state, x, y)); }
  float hitSegment(V a, V b, float radius, float restitution, V va, V vb,
                   int sound) {
    V d = b - a;
    float t = clamp(dot(p - a, d) / (dot(d, d) + 0.00001f), 0, 1);
    V q = a + d * t;
    V delta = p - q;
    float l = len(delta);
    float limit = ballRadius + radius;
    if (l >= limit)
      return 0;
    V n = unit(delta);
    p = q + n * (limit + 0.05f);
    V surface = va * (1 - t) + vb * t;
    float vn = dot(v - surface, n);
    if (vn < 0) {
      v = v - n * ((1 + restitution) * vn);
      if (sound && vn < -30)
        events |= sound;
    }
    return -vn;
  }

  // Timers are in fixed physics ticks. A resting catch uses the two
  // surfaces of the pocket, without fixing the ball to a position.
  int down[2]={}, contact[2]={};
  float gravity() const {return 490.f+90.f*gravityIndex;}
  void drive(int i,bool pressed){
    float side=i?-1.f:1.f;
    V a=pivot(i);
    float along=side*(p.x-a.x);
    int age=down[i];
    if(pressed && !age && state==Playing){
      // A rolling ball can sit just clear of the rubber between ticks.
      V axis=unit(tip(i)-a);
      V nearPoint=a+axis*clamp(dot(p-a,axis),0,flipperLength);
      contact[i]=p.y<nearPoint.y && len(p-nearPoint)<22 && len(v)<260;
    }
    if(!pressed && age && state==Playing){
      if(age<=33 && contact[i] && along>=-9 && along<80 && p.y>622 && p.y<735){
        // Aim a soft stroke just over the other bat. The arc is scaled by
        // gravity and blended into a full swing near the end of the tap.
        float distance=(i?p.x-177.f:285.f-p.x);
        float rise=clamp(p.y-625.f,24.f,110.f);
        float lift=__builtin_sqrtf(2*gravity()*rise);
        float flight=(lift+__builtin_sqrtf(2*gravity()*(rise+654.f-p.y)))/gravity();
        float blend=clamp((34.f-age)/8.f,0,1);
        blend=blend*blend*(3-2*blend);
        V pass={side*distance/flight*1.025f,-lift};
        v=v*(1-blend)+pass*blend;
        events|=FlipperHit;
      }else if(age>33 && along>=-10 && along<12 && p.y>685 && p.y<704 && len(v)<65){
        // Let a cradled ball roll off the round heel on release.
        v={side*65.f,0};
      }
      contact[i]=0;
    }
    down[i]=pressed?(age<60?age+1:60):0;
    oldFlip[i]=flip[i];
    float target=pressed?1.f:0.f;
    float speed=pressed?clamp(4.f+down[i]*.42f,4,16):12.f;
    flip[i]+=clamp(target-flip[i],-speed*dt,speed*dt);
  }
  void bat(int i){
    V a=pivot(i),b=tip(i),axis=unit(b-a);
    V surface=(b-tip(i,oldFlip[i]))*(1/dt);
    bool raised=flip[i]>.96f && down[i];
    float along=dot(p-a,axis);
    float impact=hitSegment(a,b,flipperRadius,raised?.08f:down[i]?.56f:.42f,{0,0},surface,FlipperHit);
    if(impact>0 && p.y<(a+axis*clamp(along,0,flipperLength)).y && along>-8 && along<flipperLength+4){
      if(raised){
        float roll=dot(v,axis);
        v=v+axis*(clamp(roll,-125.f,30.f)-roll);
      }
      if(down[i])contact[i]=1;
    }
  }
  void step(int mask) {
    if(state!=Paused)fans.tick();
    int oldScore=score;
    if (state != Playing && state != Ready)
      return;
    for(int i=0;i<2;i++)drive(i,(mask&(1<<i)) || (down[i]>0 && down[i]<6));
    if (state != Playing)
      return;
    if(touchdownTicks>0)--touchdownTicks;
    v.y += gravity() * dt;
    v = v * .99982f;
    p = p + v * dt;
    for (int i = 0; i < railCount(); i++) {
      const auto &w = rail(i);
      if (railTimer[i] > 0)
        railTimer[i] -= dt;
      const float pad = w.r + ballRadius;
      if ((p.x < w.a.x - pad && p.x < w.b.x - pad) ||
          (p.x > w.a.x + pad && p.x > w.b.x + pad) ||
          (p.y < w.a.y - pad && p.y < w.b.y - pad) ||
          (p.y > w.a.y + pad && p.y > w.b.y + pad))
        continue;
      bool pocket=w.b.y==pivot(0).y && ((w.b.x==pivot(0).x && flip[0]>.9f) ||
          (w.b.x==pivot(1).x && flip[1]>.9f));
      float impact = hitSegment(w.a, w.b, w.r, pocket?.1f:.69f, {0, 0}, {0, 0}, 0);
      if (w.kind && impact > 35 && railTimer[i] <= 0) {
        score += w.kind == 1 ? 25 : 50;
        events |= TargetHit;
        railTimer[i] = .15f;
      }
    }
    for (int i = 0; i < targetCount(); i++) {
      cooldown[i] = clamp(cooldown[i] - dt, 0, 1);
      V delta = p - target(i);
      float l = len(delta);
      float limit = ballRadius + radius();
      if (l < limit) {
        V n = unit(delta);
        p = target(i) + n * (limit + 0.05f);
        float vn = dot(v, n);
        if (vn < 0) {
          v = v - n * (1.71f * vn);
          if (cooldown[i] == 0) {
            v = v + n * 138;
            if(board==2)driveYards(i); else if(board==1)baseball(bases[i]); else football(i);
            cooldown[i] = 0.18f;
            events |= TargetHit;
          }
        }
      }
    }
    for(int i=0;i<2;i++)bat(i);
    // Damp the last tiny bounces in the rail/heel corner.
    for(int i=0;i<2;i++){
      V q=p-pivot(i);
      if(flip[i]>.96f && q.y<-17 && q.y>-25 && q.x*q.x<64 && dot(v,v)<900)
        v=v*.3f;
    }
    float speed = len(v);
    if (speed > 1250)
      v = v * (1250 / speed);

    if(score>oldScore)fans.cheer();
    if (score > best)
      best = score;
    slow = speed < 28 && p.y < 640 ? slow + 1 : 0;
    // A straight drop can balance on the exact center of a round rail cap.
    // Break that symmetry locally, without touching a held ball or the shooter.
    if (slow >= 36 && p.y > 280 && p.y < 610 && p.x < 440) {
      float inward = p.x < 231 ? 1.f : -1.f;
      float sideX = p.x < 231 ? p.x : 462.f-p.x;
      if (sideX < 100) {
        v.x = inward * (p.y > 535 ? 42.f : -42.f);
        slow = 0;
      }
    }
    if (slow > 350) {
      v = {p.x < 231 ? 175.f : -175.f, -310};
      slow = 0;
    }
    if (p.x > 449 && p.y > 755 && v.y > 0) {
      state = Ready;
      p = spawn;
      v = {0, 0};
    }
    if (p.y > 832 || p.x < -35 || p.x > 535) {
      if (saveTicks>0) {
        savedBall=true;
      } else {
        savedBall=false;
        fans.groan();
        lives--;
        events |= Drain;
      }
      saveTicks=0;
      state = lives > 0 ? Ready : Over;
      p = spawn;
      v = {0, 0};
      for (auto &c : cooldown)
        c = 0;
      for (auto &c : railTimer)
        c = 0;
    }
    if(saveTicks>0)--saveTicks;
  }
  int takeEvents() {
    int e = events;
    events = 0;
    return e;
  }
};
} // namespace pinball
