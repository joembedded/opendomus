# Eigene Sensoren und Aktoren am OpenDomus-XIAO

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Einführung](der_opendomus_bus_einleitung_motivation.md) · [Messkommandos](opendomus_mess_kommandos_mrsd.md) · [Aktoren](opendomus_aktoren_kommando_x.md) · [USB-Tasten](../code/arduino/xiao_samd21_test/README.md#schlaf-und-usb-diagnose)

Der [Test-Sketch](../code/arduino/xiao_samd21_test/README.md) läuft zunächst ohne externe Bauteile. Er erzeugt acht Testwerte pro Messung und speichert die Zustände einer simulierten LED und zweier simulierter Servos im RAM. Du kannst damit zuerst den ganzen Weg vom Terminal bis zur Anwendung ausprobieren.

## 1. In zwei Fenstern ausprobieren

Öffne den seriellen Monitor der Arduino-IDE auf **COM5 mit 115200 Baud**. Lass DTR aktiviert. Nach dem Öffnen meldet sich der XIAO mit `OpenDomus XIAO ready.` und einem Bedienhinweis. Sende `h` für die Hilfe oder `?` für den Status. Unbekannte Tasten ergeben einen Hinweis auf `h`. **Sende nach dem Reset einmal `v`**, damit `rx=on log=on` erscheint. Bei `log=off` bleiben alle Meldungen mit Zeitstempel aus. Starte dann im Projektverzeichnis in PowerShell das zweite Fenster für den OD-Bus.

```powershell
.\code\terminal\od_term.exe 8 12
```

COM5 und COM8 sind die Anschlüsse des Testaufbaus. Passe sie bei Bedarf an. Die `8` steht für COM8. Die `12` wählt zwölf Prüfbytes. Damit erfüllt das Terminal ab Werk sowohl Klasse 1 (`U1=3`) als auch Klasse 2 (`U2=12`). Die erste `0` in jeder Eingabe ist die Kurzadresse. Gib am Prompt `od>` jede Zeile einzeln ein und drücke Enter. Die Beispiele für COM8 zeigen den Inhalt vor `@`. Das Terminal ergänzt `$`, den Tag und CR. Warte bei `0M9` die automatische Antwort ab, bevor du den nächsten Befehl sendest.

| Eingabe auf COM8 | Was du beobachten kannst |
| --- | --- |
| `0X,3,63` | Auf COM8 kommt `>0X,3,63` zurück. Auf COM5 erscheint die Meldung unten. |
| `0X3` | COM8 liefert den gespeicherten Sollwert. COM5 zeigt die RX-Zeile ohne neue Stellmeldung. |
| `0X,3,101` | COM8 meldet `>0E,12`. Der Sollwert bleibt bei 63 Prozent. |
| `0M9` | Nach rund 100 ms kommen acht Testwerte als `>0D,...`. |
| `0S2` | Der Knoten misst still. Warte eine Sekunde. |
| `0D0` | Du erhältst die Werte von `S2`. Sie haben die Werte von `M9` ersetzt. |

Auszug aus der USB-Ausgabe nach dem ersten Befehl, mit Zeit seit dem Start.

```text
[12345 ms] RX $0X,3,63@XHOp5MKEZ96vgCB3
[12345 ms] Servo 3 (simulated) set to 63%
```

Vergleiche die Zeile hinter `RX` mit dem Echo im OD-Terminal. Sie zeigt die angenommene Anfrage einschließlich Adresse und Prüfsumme. Die zweite Zeile bestätigt den angenommenen Sollwert. Mit `c` kannst du die RX-Zeilen unabhängig von den übrigen Meldungen umschalten. Auch stille Messungen wie `0S2` erscheinen auf COM5. Abgewiesene Anfragen erzeugen keine RX-Zeile. Das Testboard gibt kein PWM-Signal aus. Bei aktivem Protokoll siehst du auch die Übergänge zwischen Wachzustand und Ruhe. Bei angeschlossenem USB simuliert der Sketch den Schlaf standardmäßig. Die Zeitstempel erfassen nur die Laufzeit der Systemuhr. Mit `v` schaltest du das gesamte Protokoll wieder aus. Öffne den Monitor **vor** dem Test. Im Dauerbetrieb mit abgetrenntem USB gibt es keine USB-Ausgabe.

## 2. Einen Eingang auswählen

Öffne [UserSensors.h](../code/arduino/xiao_samd21_test/UserSensors.h) im Sketch. Ändere beim gewünschten Beispiel die `0` am Zeilenende in `1`, etwa `#define OD_INPUTS 1`. Die Optionen sind unabhängig voneinander. [Kompiliere den Sketch und lade ihn auf den XIAO](../code/arduino/xiao_samd21_test/README.md#bauen-und-hochladen). Schließe dafür vorher den USB-Monitor. Ohne Änderung bleiben alle zehn Programme bei Testwerten.

| Schalter | Eingabe | Ergebnis bei eingeschaltetem Beispiel |
| --- | --- | --- |
| `OD_INPUTS` | `0M1` | ADC-Rohwert von A0 und Logikpegel von D1, etwa `>0D,2048,1` |
| `OD_COUNTER` | `0M2` | Stand des Impulszählers auf D2 seit dem Start, etwa `>0D,37` |
| `OD_DALLAS` | `0M3` | Temperatur des DS18B20 an D3 in °C, etwa `>0W,1,800` und danach `>0D,22.375` |

**Vor dem Verdrahten die Versorgung trennen.** Auf der [Adapterplatine](../kicad/od_xiao_samd21/README.md) gehören D6 und D7 dem OD-Bus. Verwende für die Beispiele eine gemeinsame Masse und höchstens 3,3 V an den Eingängen. [Seeed gibt für die GPIOs des SAMD21 maximal 3,3 V an](https://wiki.seeedstudio.com/Seeeduino-XIAO/). `D0` als Buskommando ist unabhängig vom Anschluss D0/A0.

### A0 und D1 ausprobieren

Schließe ein Potentiometer zwischen 3V3 und GND an und verbinde den Schleifer mit A0. Der 12-Bit-Rohwert liegt zwischen 0 und 4095. D1 hat einen internen Pull-up. Ein offener Taster liefert `1`, ein geschlossener Taster nach GND liefert `0`. Drehe das Potentiometer und wiederhole `0M1`. Mit `0D0` liest du denselben Stand nochmals, selbst wenn du inzwischen weitergedreht hast.

### Impulse auf D2 zählen

Jede fallende Flanke am Eingang D2 erhöht den Zähler. Der Interrupt zählt auch zwischen den Messaufträgen. `0M2` übernimmt den aktuellen Stand in den gemeinsamen Puffer, ohne den Zähler zurückzusetzen. `0D0` liest diese Momentaufnahme. Für den aktuellen Stand wieder `0M2` senden.

Der 32-Bit-Zähler beginnt nach Reset und nach Überlauf bei null. Für reproduzierbare Zählungen ein entprelltes Signal verwenden. Das Beispiel hält die CPU wach, weil der normale Tiefschlaf nur den OD-Bus überwacht. Bei `OD_COUNTER 1` meldet `?` daher `sleep=awake`. Für präzise, schnelle Impulse ist ein Hardwarezähler geeigneter. Andere Treiber können Interrupts kurz sperren.

### Energiebedarf und lokale Auswertung

Der Zähler zeigt das Prinzip der [Verarbeitung vor Ort](der_opendomus_bus_einleitung_motivation.md#schlafen-messen-und-vor-ort-rechnen). Auf dem Bus genügt eine Abfrage des Zählerstands, auch wenn seit der letzten Anfrage viele Impulse eingegangen sind. Ein `0T` beendet einen laufenden Messauftrag. Der lokale Impulszähler zählt weiter.

Für einen batteriebetriebenen Knoten sind zwei Fragen getrennt zu prüfen. Kann der Zähler auch bei schlafender CPU jede Flanke erfassen? Kann der Bus den Knoten rechtzeitig vor `$` wecken? Der XIAO-Sketch nutzt im STANDBY nur D7 als Weckquelle. Ein lokaler Zeitgeber für regelmäßige Statistikberechnungen würde eine zusätzliche Weckquelle und eine im Schlaf laufende Zeitbasis erfordern.

### Einen Dallas DS18B20 anschließen

Installiere für dieses Beispiel die beiden Arduino-Bibliotheken. Die folgenden Versionen wurden gemeinsam für den XIAO kompiliert.

```powershell
arduino-cli lib install "OneWire@2.3.8" "DallasTemperature@4.0.6"
```

Verbinde VDD mit 3V3, GND mit GND und DQ mit D3. Setze für einen kurzen Testaufbau einen 4,7-kΩ-Widerstand zwischen DQ und 3V3. Prüfe die Pinfolge deines Gehäuses im [DS18B20-Datenblatt](https://www.analog.com/media/en/technical-documentation/data-sheets/ds18b20.pdf). Das Beispiel verwendet eine eigene Versorgung am VDD-Pin.

Der Sketch merkt sich beim Start die Adresse des ersten Sensors. `0M3` startet die Wandlung über [DallasTemperature](https://github.com/milesburton/Arduino-Temperature-Control-Library). Nach 800 ms liest er die Temperatur aus. Die Wartedauer lässt Zeit für die Wandlung mit 12 Bit. `ErrSensor` bedeutet, dass der Sensor fehlt oder keinen plausiblen Wert liefert. Nach dem Anschließen neu starten. Für eine stille Messung `0S3` senden, etwa eine Sekunde warten und `0D0` abfragen.

## 3. Ein eigenes Messprogramm ergänzen

Für ein neues Programm brauchst du nur [UserSensors.h](../code/arduino/xiao_samd21_test/UserSensors.h). Der Sketch ruft `begin()` einmal beim Hochfahren auf. Mit `plan()` fragt er einmal pro Auftrag die Feldzahl und die Messdauer ab. Bei `R` gelten diese Angaben für jede Messung der Serie. `start()` beginnt jede einzelne Wandlung. Nur bei Abschluss ruft der Sketch `finish()` auf. Bei einem [Abbruch](protocol_contract.md#4-empfang-und-abbruch) kann der nächste Auftrag beginnen, während der externe Sensor noch arbeitet. Berücksichtige diesen Fall in deinem Treiber.

| Funktion | Deine Aufgabe |
| --- | --- |
| `begin()` | Pins und Bibliotheken einmal einrichten. Die [U-Parameter](opendomus_user_einstellungen_kommando_u.md) sind bereits geladen. |
| `plan(program)` | Anzahl der Felder und ungefähre Wartezeit in Millisekunden zurückgeben. `{0, 0}` kennzeichnet ein nicht unterstütztes Programm. |
| `start(program)` | Bei langsamen Sensoren die Wandlung starten und sofort zurückkehren. Bei direkt lesbaren Werten ist hier nichts nötig. |
| `finish(program, out)` | Nach Ablauf der Wartezeit bei Abschluss genau die angekündigten Werte in der gewünschten Reihenfolge ausgeben. |

**Beispiel für Programm 4 ohne zusätzliche Hardware.** Gib die bisherige Laufzeit der Systemuhr in Sekunden aus. Füge in `plan()` vor dem abschließenden `return` diese Zeile ein.

```cpp
if (program == 4) return {1, 10};
```

Füge in `finish()` vor der Schleife für die Zufallswerte diesen Block ein.

```cpp
if (program == 4) {
    out.counter(millis() / 1000UL);
    return;
}
```

Die 10 ms in `plan()` sind die Messdauer. Vor der automatischen Ausgabe wartet der XIAO mindestens 50 ms Busruhe ab. Nach dem Hochladen liefert `0M4` beispielsweise `>0D,42`. `0D0` liest den Wert erneut. `millis()` erfasst bei angehaltenem Systemtakt keine Schlafzeit. Für einen eigenen Messwert kannst du an derselben Stelle eine Variable oder einen Sensor auslesen.

| Aufruf in `finish()` | Inhalt eines Feldes |
| --- | --- |
| `out.number(-12)` | `-12` |
| `out.counter(1234)` | `1234` als vorzeichenloser 32-Bit-Wert |
| `out.milli(-125)` | `-0.125` aus ganzzahligen Tausendsteln |
| `out.text("ErrSensor")` | Anwendungsfehler eines einzelnen Sensors |
| `out.text("")` | Leeres Feld |

Ein Aufruf ergibt ein Feld. Bei der Ausgabe ergänzt der Sketch Kommas, Adresse, gegebenenfalls die Prüfsumme und CR. Zulässig sind ein bis zehn Felder und zusammen höchstens 188 ASCII-Zeichen einschließlich der Trennkommas. Innerhalb eines Feldes sind `,`, `$`, `>`, `@` und Steuerzeichen ausgeschlossen. Bei einer falschen Feldzahl, ungültigem Text oder Überlänge ersetzt der Sketch alle angekündigten Felder durch `Err`. So bleibt der Datensatz vollständig.

Alle Programme teilen sich **einen flüchtigen Messwertpuffer**. `D` und `D0` lesen den letzten fertigen Satz. Ein Einzelabruf bricht eine laufende Messung ab und liefert den vorherigen Datensatz oder vor dem ersten Ergebnis `E,20`. `R2,2` misst dreimal und liefert `D2`, `D1` und `D0` als Countdown. Einzelheiten stehen bei den [Messkommandos](opendomus_mess_kommandos_mrsd.md).

## 4. Einen Aktor einbinden

Öffne [UserX.h](../code/arduino/xiao_samd21_test/UserX.h). Wenn dir die Syntax `X,3,63` gefällt, kannst du die vorhandene Prüfung und die Abfrage `X3` übernehmen.

1. Richte in `beginActuators()` deinen Ausgang mit einem definierten Anfangszustand ein.
2. Ersetze in `setServo(percent)` die Simulation durch die Ansteuerung. Der Wert wurde bereits auf 0 bis 100 geprüft. Die Kanalnummer 3 ist frei gewählt und hat keine Verbindung zu Pin D3.
3. Verwende `logEvent("Servo 3 target %u%%", percent);` für eine USB-Meldung. Das doppelte Prozentzeichen erzeugt ein einzelnes `%`.
4. Prüfe zuerst `0X,3,0`, `0X,3,63` und `0X3`. Die Abfrage liefert den zuletzt angenommenen Sollwert. Für eine gemessene Istposition brauchst du einen Sensor.

### Beispiel ohne Verkabelung mit der eingebauten LED

Ersetze in `UserX.h` die beiden Funktionen `beginActuators()` und `setServo()` durch den folgenden Code. Der Name `setServo` bleibt hier erhalten, damit du `handleX()` unverändert lassen kannst. Die [Benutzer-LED des XIAO SAMD21](https://wiki.seeedstudio.com/Seeeduino-XIAO/) leuchtet bei LOW.

```cpp
inline void beginActuators() {
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);
}

inline void setServo(unsigned percent) {
    bool on = percent >= 50;
    digitalWrite(LED_BUILTIN, on ? LOW : HIGH);
    logEvent("LED %s at %u%%", on ? "on" : "off", percent);
}
```

Nach dem Hochladen schaltet `0X,3,63` die LED ein und `0X,3,20` sie aus. `0X3` liefert danach den letzten Sollwert `20`. Der Schwellwert liegt bei 50 Prozent. Dieser Umbau verwendet die Prüflänge von Kanal 3. Der unabhängige Befehl `XLED` ändert weiterhin nur den simulierten Zustand im RAM.

### Eigene Befehle und längere Aktionen

Für ein eigenes Befehlsformat kannst du `handleX()` ersetzen. Der Bus prüft vorher die Adresse und einen vorhandenen Tag. `handleX(bytes, payload, broadcast, out, capacity)` prüft die erforderliche Bytezahl für jede Funktion selbst. Für `XLED` genügen null Bytes. `XServo1` nutzt `U1` und Kanal 3 verlangt mindestens `max(2, U2)` Prüfbytes. Entscheide ausdrücklich über Broadcasts und prüfe alle Parameter vor der Aktion. Schreibe bei Erfolg nur den Inhalt hinter `X` in `out` und gib `0` zurück. Bei Fehlern gib die [Fehlernummer](opendomus_protokollspezifikation_layer_2_framing_timing.md#fehlerframe-für-alle-knotentypen) zurück. `XSilent` unterdrückt eine Antwort. Die Demo akzeptiert Broadcasts für LED und Servo 1 und bestätigt nur Einzelanfragen.

**Kurze Aufrufe halten den Bus ansprechbar.** Vermeide `delay()`, Warteschleifen und USB-Ausgaben in Interrupts. Bei `log=on` merkt sich `logEvent()` im Hauptprogramm die jüngste Meldung mit bis zu 47 Zeichen und gibt sie in einer Buspause aus. Mehrere Meldungen vor derselben Pause überschreiben einander. Wenn ein Treiber dauerhaft einen laufenden Takt benötigt, muss `UserSensors::needsClock()` für diese Zeit `true` liefern. Prüfe das insbesondere vor dem Einsatz eines echten Servos.
