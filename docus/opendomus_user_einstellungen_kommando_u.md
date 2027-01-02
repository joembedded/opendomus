# OpenDomus (OD-Bus) – User-Einstellungen (Kommando U)

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Layer 2](opendomus_protokollspezifikation_layer_2_framing_timing.md) · [Identifikation](opendomus_identifikation_kommando_i.md) · [Messkommandos](opendomus_mess_kommandos_mrsd.md)

## 1. Parameter

Mit `U` liest oder ändert der Master einen nummerierten, nicht flüchtigen Parameter. `U0` speichert die verpflichtende Kurzadresse. `U1` und `U2` legen die vom Knoten mit `I2` gemeldeten Mindestprüflängen fest. Ab `U3` ist die Belegung gerätespezifisch. Die folgende Tabelle beschreibt die Belegung des Testknotens. Der XIAO unterstützt 20 Einträge mit je höchstens 32 Nutzbytes.

| Index | Bedeutung | Erlaubte Werte | Wert bei fehlendem Eintrag auf dem XIAO |
| --- | --- | --- | --- |
| `U0` | Kurzadresse | 0 bis 255 | `0` |
| `U1` | Mindestzahl der Prüfbytes für `M`, `R`, `S` und `D` | 0 bis 16 | `3` |
| `U2` | Mindestzahl für das Lesen mit `U`. Beim Schreiben gilt `max(2, U2)` | 0 bis 16 | `12` |
| `U3` bis `U19` | Freier Text, etwa Kalibrierkoeffizienten | 0 bis 32 druckbare ASCII-Zeichen | Leerer String |

Alle Indizes sowie die Werte von `U0` bis `U2` sind dezimal ohne Vorzeichen und ohne führende Nullen. Der XIAO unterscheidet syntaktisch zulässige, aber nicht belegte Indizes von 20 bis 65535 (`E,2`) von ungültigen oder größeren Indizes (`E,12`). Bei den übrigen Parametern zählen auch Leerzeichen. Das erste Komma trennt den Index vom Wert. Der Rest bis `@` oder CR ist ein einziger String, der weitere Kommas enthalten kann. Die reservierten Zeichen `$`, `>`, `@`, CR und LF sind ausgeschlossen.

### Konfiguration und Diagnose

Die gleichen drei Einstellungen sind absichtlich auf zwei Wegen sichtbar. Über `U0`, `U1` und `U2` liest oder ändert der Master jeweils einen gespeicherten Wert. Die [Diagnose mit `I2`](opendomus_identifikation_kommando_i.md) zeigt alle drei Werte zusammen an. Die Antwort `>0I2,3,12` bedeutet `U0=0`, `U1=3` und `U2=12`. Änderungen erscheinen unmittelbar in der nächsten Diagnoseantwort.

**Jeder U-Zugriff über den Bus gehört zur Klasse 2.** Das gilt auch beim Lesen von `U0`, `U1` und `U2` selbst. Die Klasse bestimmt, welcher Parameter die Mindestprüflänge vorgibt. Sie schreibt keine feste Bytezahl vor. Mit den Werkseinstellungen benötigt selbst eine Leseanfrage für `U1` zwölf Prüfbytes, obwohl der gelesene Wert für Messkommandos nur drei fordert. Der vollständige Anfrageframe lautet `$0U1@4NnnUSAjRQ6BqgZP<CR>`. Die Übersicht über `I2` gehört zur Klasse 0 und ist ohne Tag abrufbar.

## 2. Lesen und Schreiben

```text
Lesen       $<Ziel>U<n>[@<Tag>]<CR>
Schreiben   $<Ziel>U<n>,<Wert>@<Tag><CR>
Antwort     ><Kurzadresse>U<n>,<Wert>[@<Tag>]<CR>
```

* Ohne Komma liest der Master den aktuellen Wert. Mit Komma schreibt er ihn. `U3,` setzt beim Testknoten den Text auf den leeren String. Beim [1-Wire-Knoten](../code/arduino/xiao_samd21_1wire/README.md) sind `U3` und `U4` Masken und müssen einen Zahlenwert enthalten. Eine leere Eingabe für `U0`, `U1` oder `U2` ist ungültig.
* Das Ziel ist eine Kurzadresse, `#` mit 16 kleinen Hexziffern oder `?`. Für die individuelle Adressvergabe bei mehreren fabrikneuen Knoten dient die MAC. Bei `?` verarbeitet jeder Knoten die Anfrage. Antworten können kollidieren, insbesondere wenn `?U0,<Adresse>` mehreren Knoten dieselbe Adresse zuweist. Dann die [MACs per Arbitrierung ermitteln](opendomus_busscan_arbitrierung.md) und die Werte je MAC prüfen.
* Nach erfolgreicher Speicherung antwortet der Knoten wie beim Lesen. Am Einzelknoten mit Adresse 0 liefern `?U3,123` und anschließend `?U3` jeweils `>0U3,123` (Prüffelder und CR weggelassen). Bei `U0` trägt die Bestätigung bereits die neue Kurzadresse. Fehlerantworten verwenden die unveränderte Adresse. Erneutes Schreiben desselben Werts wird bestätigt und erfordert keinen neuen Flash-Schreibvorgang.

## 3. Prüflängen und Fehler

Für Lesen und Schreiben gilt der **vor der Anfrage aktive** Wert von `U2`. Bei einer Anfrage mit Tag hat die Bestätigung gemäß Layer 2 mindestens dieselbe Prüflänge. Der XIAO übernimmt die Länge exakt. Eine Änderung von `U2` gilt ab der nächsten Anfrage. Der Master kann die Kurzadresse und beide Sicherheitsstufen unabhängig davon mit `I2` ohne Tag ermitteln.

* `0` erlaubt ungetaggte Messkommandos bei `U1=0` bzw. ungetaggtes Lesen bei `U2=0`. **Jeder U-Schreibzugriff benötigt einen Tag**, auch bei `U2=0`.
* `1` verlangt einen Tag. Wegen der [Layer-2-Regel](opendomus_protokollspezifikation_layer_2_framing_timing.md) ist die kleinste übertragbare Prüflänge 2 Byte.
* `2` bis `16` fordern mindestens die entsprechende Anzahl Prüfbytes. Die Empfehlungen sind 3 Byte für Messungen und 12 Byte für Konfiguration. Die Prüfsumme ohne Schlüssel dient der Fehlererkennung und bietet keine Zugriffskontrolle.

Auch bei `?` meldet `E,10` eine fehlerhafte Prüfsumme, `E,11` eine fehlende oder zu kurze, `E,2` einen nicht vorhandenen Index, `E,12` einen Syntax- oder Wertefehler und `E,13` einen Speicherfehler. Eine passende `U`-Anfrage beendet nach erfolgreicher Rahmenprüfung und Prüfung eines vorhandenen Tags die laufende Messung. Das geschieht [vor der Prüfung der Mindestlänge](protocol_contract.md#4-empfang-und-abbruch), auch wenn danach `E,11` folgt. Der [X-Handler](opendomus_aktoren_kommando_x.md) wählt je Funktion, ob er `U2` verwendet. Ein leeres oder mehrfaches Prüffeld wird gemäß Layer 2 verworfen. Fehler ändern den bisherigen Wert nicht.

## 4. Beispiele für das Windows-Terminal

Starte im Projektverzeichnis `.\code\terminal\od_term.exe 8 12`. Das [Terminal](../code/terminal/od_term_de.md) ergänzt die Rahmung und zwölf Prüfbytes. Ersetze die beispielhafte MAC durch eine beim [Scan](opendomus_busscan_arbitrierung.md) ermittelte Kennung. Die folgenden Schritte setzen die Werkseinstellungen und eine freie Adresse `5` voraus. Die erste Eingabe ändert die Kurzadresse dauerhaft. Die Antwortspalte lässt Tag und CR zur besseren Lesbarkeit weg.

| Eingabe | Antwort vor dem Tag |
| --- | --- |
| `#0123456789abcdefU0,5` | `>5U0,5` |
| `5I1` | `>5I1,0123456789abcdef,P0.3` bei der beispielhaften MAC |
| `5U0` | `>5U0,5` |
| `5U1,3` | `>5U1,3` |
| `5U2,12` | `>5U2,12` |
| `5U3,-0.125` | `>5U3,-0.125` |
| `5U3` | `>5U3,-0.125` |
| `5I2` | `>5I2,3,12` |

## 5. Speicher des Testknotens

Beim Start lädt der XIAO den jüngsten gültigen Parametersatz aus zwei abwechselnd beschriebenen Flash-Bereichen. Ohne gültige Daten gelten die Tabellenwerte. Die Anwendung kann die gleichen Einträge direkt [im Sketch lesen und schreiben](../code/arduino/xiao_samd21_test/README.md). Die Werte bleiben bei Reset und Spannungsverlust erhalten. Ein Firmware-Upload kann die vom Arduino-Modul `FlashStorage` belegten Bereiche überschreiben. Laufende Zähler und Statistiken hält die Anwendung in eigenen Variablen. Erst das abgeschlossene Messprogramm übernimmt die angeforderten Werte in den gemeinsamen Messwertpuffer. So braucht der Knoten für die [lokale Auswertung](opendomus_mess_kommandos_mrsd.md#6-beispiel-einer-lokalen-statistik) keine laufenden Flash-Schreibzugriffe.
