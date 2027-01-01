#pragma once
#include <cstdint>
#include <cstddef>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define INPUT 0
#define A8 62
#define A9 63
#define A10 64
#define A11 65
#define HEX 16
#define F(x) x
extern uint32_t fakeMs;
extern uint8_t pinLevels[256];
extern uint8_t pinModes[256];
uint32_t millis();
void digitalWrite(uint8_t pin, uint8_t level);
int digitalRead(uint8_t pin);
void pinMode(uint8_t pin, uint8_t mode);
struct FakeSerial {
  template<class T> void print(const T&) {}
  template<class T> void println(const T&) {}
  template<class T> void print(const T&, int) {}
  void println() {}
};
extern FakeSerial Serial;
