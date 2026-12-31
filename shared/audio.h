#pragma once
namespace pinball {
// Wire codes are one-based. The event mask uses bit (code - 1).
enum Sound { TargetHit = 1, FlipperHit = 2, Drain = 4, Fired = 8 };
struct ToneSpec {
  int hz, ms;
};
constexpr ToneSpec tones[] = {{1500, 80}, {450, 35}, {220, 250}, {850, 100}};
constexpr int toneCount = sizeof(tones) / sizeof(*tones);
} // namespace pinball
