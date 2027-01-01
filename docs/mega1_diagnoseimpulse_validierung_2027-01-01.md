# Mega1 – Laborvalidierung der unabhängigen Weichen-Diagnoseimpulse

- **Stand:** 01.01.2027
- **Geltungsbereich:** Mega1-Labor, unbelastete Test-Bench; keine Anlagenfreigabe.
- **Repository:** `Mega2560_WeichenBahnhof`
- **Branch:** `feature/mega1-diagnostic-pulse`
- **Remote-HEAD:** `7351066` (Push nach `origin/feature/mega1-diagnostic-pulse` bestätigt)

## 1. Zweck und Abgrenzung

Ein einzelner Weichenrelaisausgang soll im Diagnosebetrieb auch dann kurz angesteuert werden können, wenn der Weichenrückmelder bereits die betreffende Stellung meldet. Der Normalbefehl `CMD_SET_WEICHE (0x03)` behält dagegen seine Rückmeldungsprüfung und Spulenschonung. Es wurde **kein** normales Weichenstellverhalten für den Diagnosezweck aufgeweicht.

Die Diagnose-Lease-Bedienung macht den Automatikbetrieb bewusst unwirksam beziehungsweise schaltet ihn ab. Das ist die gewollte Architektur; ein gleichzeitiger Betrieb von Automatik und Diagnose ist **kein** geforderter Testfall.

## 2. Implementierung

| Element | Funktion |
|---|---|
| I²C-Adresse | Mega1 `0x10` |
| `0x09` – `CMD_DIAG_WEICHE_PULSE` | Frame `[0x09, index, gerade]`, `index=0..11`; `gerade=1`, `abbiegen=0` |
| `0x0A` – `CMD_DIAG_WEICHE_STOP` | Frame `[0x0A]`; beendet nur einen aktiven **Diagnose**impuls |
| Ausführung | Nur MANUELL; kein aktiver Puls, Selbsttest oder wartende normale Weichenbefehle; Cooldown wird geprüft |
| Impulsende | Mega1 beendet den Puls selbst über `WEICHE_PULSE_MS` (im geprüften Stand 500 ms) und setzt beide zugehörigen Richtungs-Ausgänge auf HIGH |
| Zustände | SOLL und normale Weichen-Warteschlange bleiben durch den Diagnosepuls unverändert; IST-/Abweichungsstatus wird nach Ende aktualisiert |
| Wechsel zu AUTOMATIK | Aktiver Diagnoseimpuls wird beim Moduswechsel beendet |

**ACK-Hinweis:** Ein positives I²C-ACK bestätigt die Aufnahme in die I²C-Warteschlange, nicht den tatsächlichen Start des Ausgangsimpulses. Dieser kann bei Sperren oder geänderten Betriebsbedingungen noch abgelehnt werden. `0x0A` ist **kein Anlagen-Nothalt**.

## 3. Laboraufbau

- Mega1-Labor: ATmega2560, USB `COM10`; unbelastete Ausgänge, keine Weichenspulen/Relaislasten angeschlossen.
- ETH-Labor: ESP32-S3, USB `COM14`, Ethernet erreichbar (IP-Endung `.89`). I²C über 3,3-V/5-V-Pegelwandler.
- Mega1 `D51` (DataReady) → ETH `GPIO36` über Pegelwandler.
- Getestete Weiche **W0**: Gerade-Ausgang `D5`, Abbiegen-Ausgang `D6`, Rückmeldeeingang `D38` (`INPUT_PULLUP`).
- Rückmeldung `D38=LOW` (GND) → Ist Abbiegen; `D38=HIGH` (offen) → Ist Gerade.
- Die Spannungspegel an D5/D6 wurden mit einem Multimeter kontrolliert; es gab keine präzise Zeitmessung.

## 4. Prüfergebnisse

| Test | Beobachtung / Ergebnis | Bewertung |
|---|---|---|
| Firmware-Kompilierung | PlatformIO `megaatmega2560` SUCCESS; RAM 2.343 B (28,6 %), Flash 20.226 B (8,0 %) | PASS |
| Upload / Flash-Verifikation | `COM10`, 20.226 B geschrieben und verifiziert, AVR-Signatur `0x1e9801`, Fuses OK | PASS |
| Grundkommunikation | Mega1 nach Upload in normaler ETH-WebUI und HMI sichtbar | PASS |
| W0 Gerade `D5` | Gezielter LOW-Impuls; anschließend selbstständig wieder HIGH | PASS |
| W0 Abbiegen `D6` | Gezielter LOW-Impuls; anschließend selbstständig wieder HIGH | PASS |
| `D38=LOW` (Ist Abbiegen) | **Beide** Diagnose-Richtungen Gerade/Abbiegen erfolgreich angesteuert | PASS |
| `D38=HIGH` (Ist Gerade) | **Beide** Diagnose-Richtungen Gerade/Abbiegen erfolgreich angesteuert | PASS |
| Pulsdauer | Rückkehr auf HIGH nach subjektiv ungefähr 0,5 s | Plausibel, nicht exakt gemessen |
| STOP bei ruhendem Ausgang | STOP über die W0-Zeilen: D5/D6 bleiben HIGH; neue Pulse danach möglich | PASS |
| Diagnose-Bedienoberfläche | Nur eine Impulsaktion gleichzeitig bedienbar beobachtet | Beobachtung, **kein** Hardware-Exklusivitätsnachweis |

## 5. Prüfumfang und offene Nachweise

- **Nicht gemessen:** genaue 500-ms-Impulsdauer; zeitliche Überlappung zweier Hardwareausgänge.
- **Nicht praktisch geprüft:** `0x0A` unterbricht einen **laufenden** Impuls; Verhalten mit angeschlossener Weichenspule/Relaislast und im Anlagenbetrieb.
- Die Python-Quellcodeprüfung `test_host/test_m1_diag_pulse.py` bestand. Der native C++-Ablauftest (`test_host/test_diag_pulse.cpp` mit `arduino_stub/`) wurde auf dem Windows-Testrechner mangels `g++` nicht ausgeführt; die Testquellen sind versioniert. Die reale AVR-Firmware wurde erfolgreich gebaut.
- Aus dem erfolgreichen Labortest folgt **keine Freigabe der Anlage** und keine neue Aussage über Nothalt, WRM-4 oder Mega3.

## 6. Git-Nachweis

| Commit | Inhalt |
|---|---|
| `e281a33` | `Add independent guarded Mega1 diagnostic relay pulses` |
| `7351066` | `Add host runtime tests for Mega1 diagnostic pulses` |

Beide Commits wurden auf `origin/feature/mega1-diagnostic-pulse` übertragen; zum Zeitpunkt der Push-Kontrolle war der Mega1-Arbeitsbaum sauber. Der bewährte Branch `v1.2-mega-i2c` wurde nicht gemergt oder verändert.

**Bewertung:** Zentrale Funktion *Diagnoseimpuls unabhängig von der Rückmeldung* an W0 (D5/D6) auf der unbelasteten Test-Bench erfolgreich bestätigt. Zusätzliche Sicherheits-/Lasttests bleiben als gesonderte Aufgaben dokumentiert.
