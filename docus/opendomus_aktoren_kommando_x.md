# OpenDomus (OD-Bus) – Freie Aktorkommandos mit X

**OpenDomus V0.2 · 30.12.2026** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Layer 2 und Fehlernummern](opendomus_protokollspezifikation_layer_2_framing_timing.md) · [Prüflänge U2](opendomus_user_einstellungen_kommando_u.md) · [XIAO-Beispiel](../code/arduino/xiao_samd21_test/UserX.h)

## Was der Bus vorgibt

Der Buchstabe `X` ist für die Anwendung reserviert. Der Geräteentwickler definiert den gesamten Inhalt hinter `X`, in Anfrage und Antwort unabhängig voneinander. Kanalnummern, Trennzeichen, Einheiten, Wertebereiche und die Bedeutung einer Bestätigung legt das Gerät fest. Auch ein leerer Inhalt ist möglich. Es gelten die druckbaren ASCII-Zeichen und die reservierten Zeichen aus Layer 2.

```text
$<Ziel>X<Anwendungsdaten>@<Tag><CR>
><Kurzadresse>X<Antwortdaten>@<Tag><CR>
><Kurzadresse>E,<Fehlernummer>[@<Tag>]<CR>
```

Jedes `X` gehört zur Sicherheitsklasse 2, auch wenn die Anwendung nur einen Wert liest. Vor jedem Aufruf der Anwendung prüft der Knoten den vollständigen Frame und die aktuell gültige Mindestlänge `U2`. Er verlangt immer einen Tag mit mindestens `max(2, U2)` und höchstens 16 Prüfbytes. Die Werkseinstellung des XIAO beträgt 12. BLAKE2s ohne Schlüssel erkennt Übertragungsfehler. Wer Zugriff auf den Bus hat, kann selbst gültige Befehle senden oder aufzeichnen und wiederholen.

Eine korrekt gerahmte Einzelanfrage an Kurzadresse oder MAC erhält genau eine Antwort. Leere oder mehrfache Prüffelder werden gemäß Layer 2 ohne Antwort verworfen. Erfolg wird mit `X` bestätigt. Kennt das Gerät den Befehl nicht, meldet es `E,1`, bei einem unbekannten Kanal oder Unterkommando `E,2` und bei einem ungültigen Wert `E,12`. Ein falscher oder nicht dekodierbarer Tag ergibt `E,10`, ein fehlender oder korrekt gebildeter, aber zu kurzer Tag `E,11`. Die Anwendung wird bei Prüffehlern nicht ausgeführt. Für Antworten gilt die Prüflängenregel aus Layer 2. Der XIAO übernimmt die Länge eines dekodierbaren Tags exakt.

Ein Broadcast kann mehrere Aktoren zugleich betreffen. Er bleibt ohne Textantwort. Die Anwendung entscheidet ausdrücklich, welche Broadcasts sie ausführt. Das Testbeispiel akzeptiert nur Einzelanfragen.

## Beispiel für einen Servo auf Kanal 3

Die folgende Belegung gilt ausschließlich für die Beispielanwendung in `UserX.h`. Das Testboard speichert den Sollwert im RAM, anfangs 0 Prozent. Es erzeugt kein PWM-Signal. Eine Antwort bestätigt den gespeicherten Sollwert. Die tatsächliche Position eines Servos lässt sich daraus nicht ableiten.

Starte das [Terminal](../code/terminal/od_term_de.md) aus dem Projektverzeichnis mit `.\code\terminal\od_term.exe 8 12`. Es ergänzt die Weckfolge, das Startzeichen, den Tag und CR. Die Tabelle zeigt die Eingabe und den Beginn der Antwort.

| Eingabe | Antwort vor dem Tag | Wirkung |
| --- | --- | --- |
| `0X,3,63` | `>0X,3,63` | Sollwert auf 63 Prozent setzen |
| `0X3` oder `0X 3` | `>0X,3,63` | Sollwert lesen |
| `0X,4,50` | `>0E,2` | Kanal nicht vorhanden |
| `0X,3,101` | `>0E,12` | Wert außerhalb von 0 bis 100 |
| `0X,FEED,123` | `>0E,1` | Anwendungsbefehl auf diesem Gerät unbekannt |

Öffne den USB-Monitor auf COM5 (115200 Baud) und schalte nach dem Reset mit `v` das Protokoll ein. Bei `log=on` meldet der XIAO nach einem erfolgreichen Stellbefehl beispielsweise `[12345 ms] Servo 3 (simulated) set to 63%`. Bei aktivierter Kommandoanzeige (`rx=on`, mit `c` umschaltbar) geht der Stellmeldung die `RX`-Zeile mit dem empfangenen Frame voraus. Auch eine erfolgreiche Abfrage erscheint als `RX`. Bei `log=off` entfallen alle Meldungen mit Zeitstempel. Abfragen, abgewiesene Stellbefehle und ignorierte Broadcasts erzeugen keine Stellmeldung.

## Eigene Anwendung einbinden

Die [Arduino-Anleitung für Sensoren und Aktoren](opendomus_arduino_sensoren_aktoren.md) zeigt den Einstieg mit `beginActuators()`, `setServo()` und `logEvent()`.

`handleX` erhält die unveränderten Zeichen hinter `X` ohne Tag oder CR und ein Kennzeichen für Broadcasts. Der [Buscode des XIAO](../code/arduino/xiao_samd21_test/OdNode.h) ruft `handleX` erst nach der Prüfung von `U2` auf. Auf Erfolg schreibt die Funktion den Antwortinhalt **ohne** `X` in den bereitgestellten Puffer und gibt 0 zurück. Bei einem Fehler liefert sie die positive Fehlernummer. Der Buscode ergänzt die Adresse, `X` bzw. `E`, den Tag und CR. Im XIAO stehen für den Antwortinhalt 194 Zeichen plus Nullzeichen bereit. Das lässt Platz für die längste Adresse und den längsten Tag.

Vor dem Auslösen einer Aktion alle Parameter prüfen. Lange Bewegungen im Hauptprogramm fortsetzen, damit die Bestätigung innerhalb des normalen Antwortfensters beginnen kann. Ein späterer PWM-Treiber muss außerdem entscheiden, ob er während einer Bewegung oder zum Halten der Position den Tiefschlaf zulässt.
