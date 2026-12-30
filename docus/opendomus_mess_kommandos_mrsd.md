# OpenDomus (OD-Bus) – Messkommandos M, R, S und D

**OpenDomus V0.2 · 30.12.2026** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Layer 2](opendomus_protokollspezifikation_layer_2_framing_timing.md) · [User-Parameter](opendomus_user_einstellungen_kommando_u.md) · [Testknoten](../code/arduino/xiao_samd21_test/README.md)

Für eigene Messwerte zeigt die [Arduino-Anleitung für Sensoren und Aktoren](opendomus_arduino_sensoren_aktoren.md), wie ein Programm die Feldzahl und die Messdauer vorgibt. Der Schnelltest verwendet den unveränderten XIAO ohne externe Sensoren. Die Protokollbeispiele ab Abschnitt 1 zeigen zur besseren Lesbarkeit einen anderen Knoten mit zwei Messwerten und `U1=0`.

## Schnelltest am XIAO über COM8

Im Projektverzeichnis in PowerShell das [OD-Terminal](../code/terminal/od_term_de.md#messkommandos-am-xiao-ausprobieren) starten.

```powershell
.\code\terminal\od_term.exe 8 3
```

Am Prompt `od>` nur die Eingabe aus der ersten Spalte tippen und **Enter** drücken. Das Terminal ergänzt Weckbytes, `$`, Prüfsumme und CR. Die Antwortspalte zeigt den Beginn der Antwort ohne Prüffeld und CR. Die erste `0` ist die Kurzadresse des XIAO. Bei `M`, `R` und `S` wählt die Ziffer **nach** dem Buchstaben das Programm. `D` und `D0` lesen immer den gemeinsamen Messwertpuffer. Bei einer anderen Kurzadresse nur die erste `0` ersetzen.

| Eingabe | Was auf der Konsole passiert |
| --- | --- |
| `0I2` | `>0I2,3,12` bestätigt Adresse 0 und die Werkseinstellungen. Drei Prüfbytes reichen für alle Messkommandos. |
| `0M` oder `0M0` | `>0W,8,900` kündigt acht Werte an. Nach rund 900 ms folgt automatisch `>0D,...`. |
| `0D` oder `0D0` | Dieselben acht Werte aus dem Puffer erneut lesen. Die Antwort beginnt mit `>0D,` bzw. `>0D0,`. |
| `0M9` | Nach rund 100 ms direkt `>0D,...` ohne Ankündigung. Mit `0D0` erneut abrufen. |
| `0S2` | Nur das Echo der Anfrage erscheint. Etwa eine Sekunde warten. |
| `0D0` | Die Werte von `S2` haben die Werte von `M9` ersetzt. Die Antwort beginnt mit `>0D0,`. |
| `0R2,2` | Nach `>0W,8,900` folgen drei Messungen mit `>0D2,`, `>0D1,` und `>0D0,`. Bis zum letzten Frame warten. |
| `0D0` | Den letzten Satz der Serie erneut lesen. Die korrekt formulierte Anfrage `0D2` fordert ein nicht unterstütztes Register an und liefert `>0E,2`. |

Alle zehn Programme erzeugen jeweils acht neue Pseudozufallswerte. Der Abruf mit `D` oder `D0` erzeugt keine neuen Werte. `W` ist eine Antwort des Knotens und wird nicht eingegeben. In der Übersicht unten entfällt das abschließende CR. Die Textblöcke in den Abschnitten 2 und 3 zeigen vollständige Frames.

## 1. Messprogramme und Register

Ein Knoten stellt bis zu zehn Messprogramme bereit. Bei `M`, `R` und `S` wählt eine einzelne Ziffer `n` von 0 bis 9 das Programm. Fehlt die Ziffer, gilt 0. So lösen `M` und `M0` dieselbe Messung aus.

**Alle Programme teilen sich ein einziges flüchtiges Register für bis zu zehn Messwerte.** Jede abgeschlossene Messung mit `M`, `S` oder `R` ersetzt den gesamten bisherigen Datensatz, auch bei einem Programmwechsel. Der Master muss daher vor dem Start eines anderen Programms alle noch benötigten Werte abholen. Nach einem Neustart ist der Puffer leer. `D` und `D0` lesen denselben Datensatz beliebig oft. Die Antwort enthält keine Programmnummer.

| Anfrage | Ablauf | Beispiel am Knoten 5 |
| --- | --- | --- |
| `M[n]` | Einmal messen, Ergebnis speichern und automatisch senden | `$5M2` → `>5W,2,900` → `>5D,22.9,43.7` |
| `R[n],k` | Einmal messen und k-mal wiederholen, pro Messung speichern und senden | `$5R2,1` → `>5W,2,900` → `>5D1,22.9,43.7` → `>5D0,23.0,43.6` |
| `S[n]` | Einmal messen und speichern, ohne Ankündigung und ohne automatische Ausgabe | `$?S2` → Stille |
| `D` oder `D0` | Letzten Datensatz lesen, ohne Messung und ohne Löschen | `$5D0` → `>5D0,23.0,43.6` |

### Sicherheitsklasse 1 für alle Messkommandos

Für `M`, `R`, `S` und `D` prüft der Knoten vor der Ausführung die Mindestlänge aus [`U1`](opendomus_user_einstellungen_kommando_u.md). Das gilt für alle Programmnummern, auch beim Broadcast und beim reinen Lesen des Puffers. Den aktuellen Wert kann der Master mit [`I2`](opendomus_identifikation_kommando_i.md) ohne Tag ermitteln.

Bei der Werkseinstellung `U1=3` muss der Tag mindestens drei Prüfbytes enthalten. Fehlt er oder ist er zu kurz, antwortet der Knoten auf Einzelanfragen für `M`, `R` und `D` mit `E,11`. Ein abgelehntes `S` bleibt still und lässt das bisherige Messergebnis unverändert. Fehlerhafte Broadcasts bleiben ebenfalls still. Bei `U1=0` sind Anfragen ohne Tag zulässig. Bei `U1=1` gilt die kleinste in Layer 2 zulässige Taglänge von zwei Byte.

Bei einer Anfrage mit Tag hat die Antwort gemäß [Layer 2](opendomus_protokollspezifikation_layer_2_framing_timing.md) mindestens die Prüflänge der Anfrage. Der XIAO übernimmt die Länge exakt. Bei `M` und `R` gilt das für `W` und für jeden automatisch gesendeten Datenframe. Ein späterer Abruf per `D` hat seine eigene Prüflänge. Die gekürzten Beispiele ohne Tag setzen `U1=0` voraus. Auf der Leitung endet jeder Frame mit CR.

## 2. Einmal messen mit M

`W,<Anzahl>,<Wartezeit>` kündigt die Anzahl der Werte pro Datensatz und die ungefähre Messdauer in ganzen Millisekunden an. Die Messzeit läuft ab dem Ende des Anfrage-CR. Die Ankündigung beginnt im regulären Antwortfenster von 3 bis 100 Zeichenzeiten. Die Wartezeit umfasst die Messung bis zur Bereitstellung des Ergebnisses, die Übertragung des Datenframes kommt hinzu.

```text
$5M<CR>
>5W,2,900<CR>
>5D,22.9,43.7<CR>
```

Der Master hält den Bus bis zum Ende des Datenframes frei. Kann der Knoten den Datenframe **vor Ablauf von 300 ms** beginnen, darf er `W` weglassen. Dann gilt für das erste `>` ausnahmsweise die Grenze von weniger als 300 ms statt 100 Zeichenzeiten. Die Mindestwartezeit von 3 Zeichenzeiten bleibt bestehen. Ab 300 ms ist `W` Pflicht. Nach einer Ankündigung wartet der Master die angegebene Messdauer mit einer Reserve für Gerät, Leitung und Betriebssystem ab. Bleibt die Antwort aus, kann er nach Ablauf der Wartezeit und bei freiem Bus mit `D0` den Puffer abfragen. Ohne neue Messung enthält er gegebenenfalls noch das vorherige Ergebnis.

Ein automatisches Ergebnis von `M` trägt immer `D` ohne Ziffer, auch bei `M2`. Der Master kennt das Programm aus der offenen Anfrage.

## 3. Wiederholen mit R

Die dezimale Zahl `k` nennt die **zusätzlichen** Wiederholungen. `R,2` und `R0,2` sind gleichwertig. Der Testknoten unterstützt 0 bis 65535 ohne führende Nullen. Bei `k=0` findet genau eine Messung statt. Er kündigt die Serie einmal mit `W` an. Die Zeit gilt für eine Messung. Nach dem CR jedes Datenframes außer `D0` beginnt die nächste Messung. Der Master hält den Bus bis einschließlich `D0` frei.

```text
$5R2,2<CR>
>5W,2,900<CR>
>5D2,22.7,46.12<CR>
>5D1,22.2,46.11<CR>
>5D0,22.3,46.22<CR>
```

Hinter `D` steht hier die Zahl der noch ausstehenden Messungen. `R2,999` liefert 1.000 Datensätze von `D999` bis `D0`, `R2,0` genau einen mit `D0`. Jeder Schritt überschreibt den gemeinsamen Puffer. Nach der Serie liefert eine Anfrage mit `D0` genau den letzten Satz. `D2` und `D1` sind in dieser Serie Zählerstände und wählen keine Register aus.

## 4. Still messen mit S und später lesen mit D

`S` startet dieselbe Messung wie `M`. Der Knoten sendet bei `S` keinerlei Antwort, auch im Fehlerfall. Für eine parallele Messung sendet der Master zum Beispiel `$?S3<CR>`, wartet die bekannte Messdauer ab und fragt nacheinander `$5D0<CR>`, `$6D0<CR>` usw. ab. Andere Teilnehmer können die Leitung während der stillen Messung nutzen. Broadcasts mit Textantwort (`M`, `R`, `D`) sind nur bei genau einem antwortenden Knoten zulässig.

`D` antwortet mit `D,...`, `D0` mit `D0,...`. Für den Testknoten gelten folgende Fälle.

* Vor dem ersten Ergebnis melden `D` und `D0` den Fehler `E,20`.
* Solange eine Messung läuft, melden `D`, `D0` und ein weiterer Start mit `M` oder `R` den Fehler `E,21`. Ein weiterer Auftrag mit `S` bleibt wirkungslos.
* Anfragen mit `D1` bis `D9` ergeben immer `E,2`, auch wenn das gleichnamige Messprogramm existiert. Das gilt bei gültiger Prüflänge und Einzeladressierung. Auch fehlende Programme melden bei `M` oder `R` den Fehler `E,2`.

Ungültige Parameter ergeben `E,12`. Die [Fehlernummern in Layer 2](opendomus_protokollspezifikation_layer_2_framing_timing.md) gelten für alle Sensoren. Fehlerhafte Broadcasts bleiben stumm.

## 5. Datenformat und Testwerte

Ein Satz umfasst ein bis zehn kommaseparierte ASCII-Felder. Auch leere Felder zählen als Messwerte. Zulässig sind beispielsweise `D,22.9,43.7`, `D,Err123,Err234`, `D,,43.7` und `D,22.9,`. Das Dezimalzeichen ist der Punkt. Reservierte Zeichen gemäß Layer 2 und Kommas innerhalb eines Werts sind ausgeschlossen. Die Anzahl stammt aus `W` oder der bekannten Programmbeschreibung. Bei ausschließlich leeren Werten ist auch die Kurzform `D,` zulässig. Bei zwei erwarteten Werten entspricht sie `D,,` und liefert zwei leere Zeichenketten. Ohne bekannte Feldzahl ist diese Kurzform mehrdeutig. Beim späteren Abruf über `D0` braucht der Master für die Zuordnung die Beschreibung des zuletzt ausgeführten Programms. Der XIAO gibt in [Sample.h](../code/arduino/xiao_samd21_test/Sample.h) für jedes Feld eine Position aus und begrenzt die Nutzdaten auf 188 Zeichen einschließlich der Trennkommas.

Der XIAO erzeugt in der Standardkonfiguration pro Messung acht Pseudozufallswerte von −20.000 bis 99.999 mit drei Nachkommastellen. Programme 0 bis 8 dauern jeweils etwa 900 ms. Programm 9 dauert etwa 100 ms und demonstriert bei `M9` die direkte Antwort. Auch `R9` sendet eine Ankündigung. Die IDLE-Funktion darf keinen Messtermin verzögern.
