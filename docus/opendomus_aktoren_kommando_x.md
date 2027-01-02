# OpenDomus (OD-Bus) – Individuelle Kommandos mit X

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Layer 2 und Fehlernummern](opendomus_protokollspezifikation_layer_2_framing_timing.md) · [Einstellungen U1 und U2](opendomus_user_einstellungen_kommando_u.md) · [XIAO-Beispiel](../code/arduino/xiao_samd21_test/UserX.h)

## Was der Bus vorgibt

Der Buchstabe `X` ist für die Anwendung reserviert. Der Geräteentwickler definiert den gesamten Inhalt hinter `X`, in Anfrage und Antwort unabhängig voneinander. Kanalnummern, Trennzeichen, Einheiten, Wertebereiche und die Bedeutung einer Bestätigung legt das Gerät fest. Auch ein leerer Inhalt ist möglich. Es gelten die druckbaren ASCII-Zeichen und die reservierten Zeichen aus Layer 2.

```text
$<Ziel>X<Anwendungsdaten>[@<Tag>]<CR>
><Kurzadresse>X<Antwortdaten>[@<Tag>]<CR>
><Kurzadresse>E,<Fehlernummer>[@<Tag>]<CR>
```

Die Anwendung entscheidet pro Funktion über die Mindestprüflänge. Der Bus prüft zuvor den vollständigen Frame und jeden vorhandenen Tag. Ohne Tag erhält der Handler die Länge 0, sonst die Zahl der geprüften Bytes (2 bis 16). BLAKE2s ohne Schlüssel erkennt Übertragungsfehler. Wer Zugriff auf den Bus hat, kann selbst gültige Befehle senden oder aufzeichnen und wiederholen. Für gefährliche Aktionen muss die Anwendung zusätzliche Freigaben vorsehen.

Ein Knoten mit `X`-Handler muss auf jede korrekt gerahmte, an ihn gerichtete `X`-Anfrage mit `X` oder `E` antworten. Leere oder mehrfache Prüffelder werden gemäß Layer 2 ohne Antwort verworfen. Bei unbekanntem Anwendungsbefehl meldet der Handler `E,1`, bei einem unbekannten Kanal oder Unterkommando `E,2` und bei einem ungültigen Wert `E,12`. Ein falscher oder nicht dekodierbarer Tag ergibt `E,10`, ein fehlender Pflicht-Tag oder ein korrekt gebildeter, aber zu kurzer Tag `E,11`. Ein falscher Tag verhindert den Aufruf des Handlers. Die Prüfung der Mindestlänge gehört in den Handler. Für Antworten gilt die Prüflängenregel aus Layer 2. Der XIAO übernimmt die Länge eines dekodierbaren Tags exakt.

Ein Broadcast kann mehrere Aktoren zugleich betreffen. Die Antworten können kollidieren. Für eine eindeutige Rückmeldung die Aktoren anschließend einzeln abfragen. Die Anwendung entscheidet ausdrücklich, welche Broadcasts sie ausführt. Die Demo akzeptiert Broadcasts für LED und Servo 1. Kanal 3 lehnt einen Broadcast mit `E,2` ab und behält seinen Wert.

Eine passende `X`-Anfrage beendet nach erfolgreicher Rahmen- und Tagprüfung eine laufende Messung, bevor der Handler über die Aktion entscheidet. Das gilt auch bei `?X`. Der [Stoppbefehl `T`](protocol_contract.md#4-empfang-und-abbruch) beendet Messaufträge und periodische Datenausgaben. Soll eine laufende Aktorbewegung gestoppt werden, braucht die Anwendung dafür eine eigene Funktion.

## Drei Prüflängen ausprobieren

Alle Zustände sind simuliert. Jede Zeile verwendet den zweiten Startparameter des Terminals aus der ersten Spalte.

| Prüfbytes | Eingaben an COM8 | Ergebnis bei Werkseinstellungen |
| --- | --- | --- |
| 0 | `0XLED=1`, `0XLED` | `>0XLED=1` ohne Tag. Nur 0 oder 1 sind gültig. |
| 3 | `?XServo1=63`, `0XServo1` | Beide Anfragen ergeben `>0XServo1=63`. Prüflänge gemäß `U1`. |
| 12 | `0X,3,63`, `0X3` | `>0X,3,63`. Mindestens `max(2,U2)`. |

Der vollständige Broadcast `$?XServo1=63@LY0/<CR>` führt zu `handleX(3, "Servo1=63", true, out, capacity)`. Die [verbindliche Definition](protocol_contract.md#8-anwendungsbefehle-x) enthält auch die Rückgabewerte.

## Beispiel für einen Servo auf Kanal 3

Die folgende Belegung gilt ausschließlich für die Beispielanwendung in `UserX.h`. Das Testboard speichert den Sollwert im RAM, anfangs 0 Prozent. Es erzeugt kein PWM-Signal. Eine Antwort bestätigt den gespeicherten Sollwert. Die tatsächliche Position eines Servos lässt sich daraus nicht ableiten.

Starte das [Terminal](../code/terminal/od_term_de.md) aus dem Projektverzeichnis mit `.\code\terminal\od_term.exe 8 12`. Es ergänzt bei Bedarf die Weckfolge sowie das Startzeichen, den Tag und CR. Die Tabelle zeigt die Eingabe und den Beginn der Antwort.

| Eingabe | Antwort vor dem Tag | Wirkung |
| --- | --- | --- |
| `0X,3,63` | `>0X,3,63` | Sollwert auf 63 Prozent setzen |
| `0X3` oder `0X 3` | `>0X,3,63` | Sollwert lesen |
| `0X,4,50` | `>0E,2` | Kanal nicht vorhanden |
| `0X,3,101` | `>0E,12` | Wert außerhalb von 0 bis 100 |
| `0X,FEED,123` | `>0E,1` | Anwendungsbefehl auf diesem Gerät unbekannt |

Öffne den USB-Monitor auf COM5 (115200 Baud) und schalte nach dem Reset mit `v` das Protokoll ein. Bei `log=on` meldet der XIAO nach einem erfolgreichen Stellbefehl beispielsweise `[12345 ms] Servo 3 (simulated) set to 63%`. Bei aktivierter Kommandoanzeige (`rx=on`, mit `c` umschaltbar) geht der Stellmeldung die `RX`-Zeile mit dem empfangenen Frame voraus. Auch eine erfolgreiche Abfrage erscheint als `RX`. Bei `log=off` entfallen alle Meldungen mit Zeitstempel. Abfragen und abgewiesene Stellbefehle erzeugen keine Stellmeldung.

## Eigene Anwendung einbinden

Die [Arduino-Anleitung für Sensoren und Aktoren](opendomus_arduino_sensoren_aktoren.md) zeigt den Einstieg mit `beginActuators()`, `setServo()` und `logEvent()`.

Der [Buscode des XIAO](../code/arduino/xiao_samd21_test/OdNode.h) übergibt die tatsächliche Prüflänge, die unveränderten Zeichen hinter `X` ohne Tag oder CR und ein Kennzeichen für Broadcasts. Bei Erfolg schreibt die Funktion den Antwortinhalt **ohne** `X` in den bereitgestellten Puffer und gibt 0 zurück. Bei einem Fehler liefert sie die positive Fehlernummer. Der Buscode ergänzt bei einer Antwort die Adresse, `X` bzw. `E`, gegebenenfalls den Tag und CR. Im XIAO stehen für den Antwortinhalt 194 Zeichen plus Nullzeichen bereit. Das lässt Platz für die längste Adresse und den längsten Tag.

Vor dem Auslösen einer Aktion alle Parameter prüfen. Lange Bewegungen im Hauptprogramm fortsetzen, damit die Bestätigung innerhalb des normalen Antwortfensters beginnen kann. Ein späterer PWM-Treiber muss außerdem entscheiden, ob er während einer Bewegung oder zum Halten der Position den Tiefschlaf zulässt.
