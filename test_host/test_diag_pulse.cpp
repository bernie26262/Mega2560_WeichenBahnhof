#include "Arduino.h"
#include "WeichenHub.h"
#include <cassert>
#include <cstdio>

uint32_t fakeMs = 1000;
uint8_t pinLevels[256] = {};
uint8_t pinModes[256] = {};
FakeSerial Serial;
uint32_t millis() { return fakeMs; }
void pinMode(uint8_t pin, uint8_t mode) { pinModes[pin] = mode; }
void digitalWrite(uint8_t pin, uint8_t level) { pinLevels[pin] = level; }
int digitalRead(uint8_t pin) { return pinLevels[pin]; }
const WPins WEICHEN_PINS[NUM_WEICHEN] = {
  {5,6,255,38,false}, {7,8,255,39,false}, {9,10,255,40,false},
  {11,12,255,41,false}, {13,14,255,42,false}, {15,16,255,43,false},
  {17,18,70,44,true}, {19,20,71,45,true}, {21,22,72,46,true},
  {23,24,73,47,true}, {25,26,74,48,true}, {27,28,75,49,true}
};
static void setupInputs() {
  for (const auto& p: WEICHEN_PINS) { pinLevels[p.pinRueck] = HIGH; }
}
int main() {
  setupInputs();
  WeichenHub hub;
  hub.begin();
  // W0: Ist == GERADE (HIGH); Diagnose muss trotzdem die Gerade-Spule pulsen.
  assert(hub.startDiagPulse(0, true));
  assert(pinLevels[5] == LOW && pinLevels[6] == HIGH);
  assert(hub.isDiagPulseActive());
  assert(!hub.startDiagPulse(1, false)); // Nur ein Spulenimpuls zeitgleich
  assert(!hub.startSelftest());         // Selbsttest darf Timer nicht verlieren
  const auto sollVorher = hub.buildWeichenBits();
  assert(!hub.enqueueWeiche(1, false)); // Keine Normal-Queue waehrend Diagnose
  fakeMs += 499; hub.update();
  assert(pinLevels[5] == LOW);
  fakeMs += 1; hub.update();
  assert(!hub.isDiagPulseActive());
  assert(pinLevels[5] == HIGH && pinLevels[6] == HIGH);
  assert(hub.buildWeichenBits() == sollVorher);
  assert(!hub.startDiagPulse(0, true)); // Cooldown
  fakeMs += 500;
  assert(hub.startDiagPulse(0, false));
  assert(pinLevels[5] == HIGH && pinLevels[6] == LOW);
  // Simuliere physische Rueckmeldung ABBIEGEN nach dem Puls.
  pinLevels[38] = LOW;
  fakeMs += 80;
  assert(hub.stopDiagPulse());
  assert(pinLevels[5] == HIGH && pinLevels[6] == HIGH);
  assert(!hub.stopDiagPulse());
  assert(hub.buildWeichenBits() == sollVorher); // Soll nicht mutiert
  assert((hub.buildWeichenOkBits() & 1u) == 0u); // Fehler wird erkennbar
  assert(!hub.startDiagPulse(0, true)); // Cooldown gilt nach STOP ebenfalls
  fakeMs += 500;
  assert(!hub.startDiagPulse(NUM_WEICHEN, true)); // Bereichspruefung
  // Reduktion bei W6 muss erhalten bleiben (Sonderfall: immer aktiv).
  const uint8_t oldReduction = pinLevels[70];
  assert(hub.startDiagPulse(6, false));
  assert(pinLevels[70] == oldReduction);
  fakeMs += 500; hub.update();
  assert(pinLevels[70] == LOW); // W6 stets Reduktion aktiv
  // Normalbetrieb: wenn bereits richtig, kein Impuls.
  assert(hub.enqueueWeiche(1, true));
  hub.update();
  assert(pinLevels[7] == HIGH && pinLevels[8] == HIGH);
  // Normalimpuls blockiert Selbsttest ebenfalls.
  assert(hub.enqueueWeiche(1, false));
  hub.update();
  assert(pinLevels[8] == LOW);
  assert(!hub.startSelftest());
  assert(!hub.stopDiagPulse()); // STOP darf normalen Impuls nicht beenden
  assert(pinLevels[8] == LOW);
  fakeMs += 500; hub.update();
  assert(pinLevels[8] == HIGH);
  puts("PASS: already-in-position diag fires, one coil, 500ms off, early stop, cooldown, unchanged target, mismatch, reduction, normal behavior, selftest guard");
}
