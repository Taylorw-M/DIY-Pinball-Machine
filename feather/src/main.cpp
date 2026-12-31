#include "../../shared/audio.h"
#include <Arduino.h>
// Physical controls: NO -> GPIO, COM -> GND. Active low.
constexpr int LEFT = 12, RIGHT = 27, SPEAKER = 14, LINK_RX = 25, LINK_TX = 13;
HardwareSerial featherUart(1);
class Button {
  int pin;
  bool stable = false, raw = false;
  uint32_t changed = 0;

public:
  Button(int p) : pin(p) {}
  void begin() {
    pinMode(pin, INPUT_PULLUP);
    stable = raw = digitalRead(pin) == LOW;
    changed = millis();
  }
  bool update(uint32_t now) {
    bool r = digitalRead(pin) == LOW;
    if (r != raw) {
      raw = r;
      changed = now;
    }
    if (now - changed >= 5)
      stable = raw;
    return stable;
  }
};
Button left(LEFT), right(RIGHT);
void play(int code) {
  if (code >= 1 && code <= pinball::toneCount) {
    auto t = pinball::tones[code - 1];
    tone(SPEAKER, t.hz, t.ms);
  }
}
struct Parser {
  char buf[24];
  size_t n = 0;
  bool overflow = false;
  void poll(Stream &s) {
    while (s.available()) {
      char c = s.read();
      if (c == '\n') {
        if (!overflow && n == 3 && buf[0] == 'S' && buf[1] == ',' &&
            buf[2] >= '1' && buf[2] <= '4')
          play(buf[2] - '0');
        n = 0;
        overflow = false;
      } else if (c != '\r') {
        if (n < sizeof(buf))
          buf[n++] = c;
        else
          overflow = true;
      }
    }
  }
} usbParser, linkParser;
void setup() {
  Serial.begin(115200);
  featherUart.begin(115200, SERIAL_8N1, LINK_RX, LINK_TX);
  left.begin();
  right.begin();
  pinMode(SPEAKER, OUTPUT);
  digitalWrite(SPEAKER, LOW);
}
void loop() {
  uint32_t now = millis();
  int mask = (left.update(now) ? 1 : 0) | (right.update(now) ? 2 : 0);
  static int last = -1;
  static uint32_t sent = 0;
  if (mask != last || now - sent >= 20) {
    Serial.printf("B,%d\n", mask);
    featherUart.printf("B,%d\n", mask);
    last = mask;
    sent = now;
  }
  usbParser.poll(Serial);
  linkParser.poll(featherUart);
  delay(1);
}
