#pragma once
namespace pinball {
enum Mode { Ready, Playing, Over, Menu, Paused, Settings };
enum Action {
  None,
  Start,
  Options,
  Launch,
  Pause,
  Resume,
  Home,
  Gravity,
  Back, Board
};
struct Button {
  int x, y, w, h;
  Action action;
};
constexpr Button controls[] = {
    {85, 453, 310, 64, Start},      {85, 534, 310, 56, Options},
    {128, 558, 192, 64, Launch},    {360, 4, 115, 48, Pause},
    {85, 453, 310, 64, Resume},     {85, 534, 310, 56, Home},
    {85, 453, 310, 64, Gravity}, {85, 534, 310, 56, Back}, {85,375,310,63,Board}};
inline bool visible(int state, Action a) {
  switch (state) {
  case Menu:
  case Over:
    return a == Start || a == Options;
  case Ready:
    return a == Launch || a == Pause;
  case Playing:
    return a == Pause;
  case Paused:
    return a == Resume || a == Home;
  case Settings:
    return a == Board || a == Gravity || a == Back;
  default:
    return false;
  }
}
inline Action at(int state, int x, int y) {
  for (auto b : controls)
    if (visible(state, b.action) && x >= b.x && x < b.x + b.w && y >= b.y &&
        y < b.y + b.h)
      return b.action;
  return None;
}
constexpr float scale = .9f;
inline float screenX(float x) { return 15 + x * scale; }
inline float screenY(float y) { return 54 + y * scale; }
} // namespace pinball
