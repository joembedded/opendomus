# OpenDomus-Terminal unter Windows

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../../ausgangsbasis/opendomus-od-bus/LICENSE)

## Schnellstart an COM8

In PowerShell im Verzeichnis `code\terminal` starten. Andere Programme müssen den COM-Port vorher freigeben.

```powershell
.\od_term.exe 8 3
```

Der erste Parameter ist die Portnummer ohne `COM`. Das Terminal verwendet **9.600 Baud, 8N1** ohne Flusssteuerung. Der zweite Parameter bestimmt die Anzahl der BLAKE2s-Prüfbytes für alle gesendeten Anfragen einschließlich Scan.

Vor regulären Anfragen und jedem einzelnen Scan-Schritt sendet das Terminal drei Nullbytes (`00 00 00` in Hex) und lässt danach etwa 10 ms Pause bis zum `$`. Die drei Bytes brauchen bei 9.600 Baud zusammen 3,125 ms. Der Windows-Timer berücksichtigt diese Sendezeit zusätzlich zur Pause. USB-Pufferung und Systemlast können den tatsächlichen Abstand verändern. Die Weckbytes bleiben außerhalb der Prüfsumme und der Textanzeige. Bei der Übernahme einer laufenden Einzelmessung mit `M` oder `R` ist das Ziel wach. Dann beginnt die Anfrage direkt mit `$`.

| Aufruf | Wirkung |
| --- | --- |
| `od_term 8` oder `od_term 8 0` | Ohne Prüffeld senden |
| `od_term 8 3` | Drei Prüfbytes, vier Base64-Zeichen |
| `od_term 8 16` | 16 Prüfbytes, 22 Base64-Zeichen |

Bei aktivierter Prüfung sind gemäß [Layer 2, Abschnitt 4](../../docus/opendomus_protokollspezifikation_layer_2_framing_timing.md) **2 bis 16 Byte** zulässig. Der Wert 1 ist deshalb ausgeschlossen.

## Bedienung

| Eingabe | Funktion |
| --- | --- |
| `?I` und Eingabetaste | Identifikation per Broadcast. Mehrere Antworten können kollidieren. |
| `3I` und Eingabetaste | Kurzadresse 3 ansprechen |
| `#0123456789abcdefI` und Eingabetaste | Eine MAC direkt ansprechen |
| `$` am leeren Prompt, ohne Enter | Letztes Messziel mit `T` stoppen. Nach `?S` betrifft das alle Knoten. |
| `0T` oder `?T` mit Enter | Knoten 0 bzw. alle Knoten stoppen. Jeder bestätigt mit `T`. |
| Leere Eingabe | Nichts senden |
| Rücktaste | Letztes Zeichen löschen |
| Tab | Bisherige Liste ersetzen und Scan starten |
| F2 | Bisher gefundene MACs erneut anzeigen |
| Esc | Laufenden Scan abbrechen, sonst Terminal beenden |

Nach der Zieladresse folgt ein mit einem Großbuchstaben beginnender Befehl wie `M9` oder `XServo1=63`. Maximal 1.024 druckbare ASCII-Zeichen eingeben. Das Terminal ergänzt `$`, gegebenenfalls `@` und den Base64-Tag ohne Padding sowie ein einzelnes CR. Innerhalb einer Befehlszeile sind `$`, `>` und `@` reserviert. Die Parameter der einzelnen Kommandos prüft der Knoten.

Bei drei Prüfbytes sendet `?I` die Zeichenfolge `$?I@+Ey/` gefolgt von CR. Beispiel mit einem antwortenden Knoten gemäß [Identifikation](../../docus/opendomus_identifikation_kommando_i.md) und Layer 2.

```text
od> ?I
$?I@+Ey/  [to ?] [cmd I] [B2S 3 OK]
>3I0,Test-Sensor-ODB,V0.3@onLZ  [from 3] [cmd I0] [data Test-Sensor-ODB,V0.3] [B2S 3 OK]
```

Die erste Zeile mit `$` ist das tatsächlich empfangene Echo. Auf einem leeren OD-Bus endet die Ausgabe dort. Die Zeile mit `>` stammt vom Knoten. Das Terminal zeigt beide Richtungen auch während des Tippens an. Ein neues Startzeichen verwirft einen unvollständigen Frame.

Das Terminal prüft vorhandene Tags mit der empfangenen Länge. `[***B2S-ERROR***]` kennzeichnet einen fehlerhaften Tag oder einen unpassenden Prüfmodus zur letzten offenen Anfrage. Eine Antwort darf bei aktivierter Prüfung mehr Prüfbytes enthalten als die Anfrage. `[unexpected reply]` weist auf eine unpassende Kurzadresse oder ein unerwartetes Kommando hin. Fehlerhafte Frames bleiben zur Diagnose sichtbar. Eine neue Eingabe kann während des Empfangs vorgemerkt werden.

## Messkommandos am XIAO ausprobieren

Mit `.\od_term.exe 8 3` starten. Am Prompt `od>` zuerst **`0M` eingeben und Enter drücken**. Die `0` ist die Kurzadresse, `M` der Messbefehl. Die Prüfbytes ergänzt das Terminal. Die Messkommandos gehen über COM8. COM5 dient der USB-Diagnose des XIAO.

So sah eine Messung am Testknoten aus. Die zusätzlichen Diagnosefelder des Terminals sind hier ausgeblendet.

```text
od> 0M
$0M@9ZRh
>0W,8,900@x0iI
>0D,4.918,6.952,-12.746,8.235,11.941,-18.097,54.395,-7.566@jSSS
```

Die Zeile mit `$` ist das Echo. `>0W,8,900` kündigt acht Werte nach etwa 900 ms an. Die Zeile mit `>0D,` folgt von selbst. Der Sketch erzeugt pro Messung acht Pseudozufallswerte von −20.000 bis 99.999 mit drei Nachkommastellen. Zum Vergleich jetzt `0D` eingeben. Es erscheinen dieselben acht Werte noch einmal.

### Alle Eingaben für Knoten 0

Bei `M`, `R` und `S` wählt die Ziffer nach dem Buchstaben eines von zehn [Messprogrammen](../../docus/opendomus_mess_kommandos_mrsd.md). Ohne Ziffer ist Programm 0 gemeint.

| Eingabe am Prompt | Wirkung |
| --- | --- |
| `0M`, `0M0` bis `0M8` | Einmal messen. Erst `W,8,900`, dann automatisch `D` mit acht Werten. |
| `0M9` | Einmal messen. Direkt `D` nach etwa 100 ms. |
| `0S`, `0S0` bis `0S9` | Still messen. Nur das Anfrage-Echo erscheint. |
| `0D` oder `0D0` | Den zuletzt abgeschlossenen Datensatz lesen, unabhängig vom Programm. Es gibt nur einen Puffer für bis zu zehn Werte. `0D1` bis `0D9` liefern `>0E,2`. |
| `0R,2`, `0R0,2` bis `0R9,2` | Drei Messungen. Einmal `W`, danach `D2`, `D1` und `D0`. Auch `0R9,2` beginnt mit `W`. |

**Stille Messung ausprobieren.** `0S2` eingeben, etwa eine Sekunde warten, dann `0D0` eingeben. Mit `?S2` starten alle angeschlossenen Knoten gleichzeitig. Anschließend jeden Knoten einzeln abfragen. Eine zu frühe Abfrage bricht die Messung ab und liest den vorigen Satz. `E,20` bedeutet, dass seit dem Neustart noch kein Ergebnis vorliegt.

**Messreihe ausprobieren.** Bei `0R2,2` wählt die erste 2 das Programm. Die Zahl nach dem Komma gibt die zusätzlichen Wiederholungen an (0 bis 65535). Während der Serie zählt der Knoten die verbleibenden Messungen bis `D0` herunter. Danach liest `0D0` den letzten Satz der Serie. Jede abgeschlossene Messung überschreibt den Puffer, auch beim Programmwechsel. Zum schnellen Vergleich erzeugt `0R9,4` fünf Datensätze mit jeweils etwa 100 ms Messzeit.

Das Terminal prüft die Adressierung, die Prüflängen und die Reihenfolge der Antworten. Während `M` oder `R` darf eine Anfrage an dasselbe Ziel oder ein Broadcast die Messung ersetzen. Für einen Scan oder ein anderes Einzelziel zuerst stoppen. Es wartet auf die erste Antwort bis zu 300 ms zuzüglich 500 ms Reserve und nach `W` jeweils die Messdauer zuzüglich 500 ms. Bei Zeitüberschreitung wird die Sperre aufgehoben. Vor dem erneuten Senden auf Busruhe achten.

### Laufende Ausgabe stoppen

`0R9,99` absenden. Am leeren Prompt **`$` drücken**, ohne Enter. Das Terminal merkt sich das ursprüngliche Ziel einschließlich einer direkten MAC-Adresse und sendet im nächsten passenden Fenster `0T` bzw. den entsprechenden MAC-Befehl. `>0T` bestätigt den Stopp. Auch `0I2` oder `0D` lösen die Serie ab. Bei `0D` erhältst du den letzten vollständig gemessenen Satz. Ein einzelnes `$` auf dem Draht ist lediglich der Beginn eines neuen Frames.

Das Terminal wartet mindestens 16 ms ab beobachteter Busaktivität. Bei laufendem Empfang, ausstehendem Echo oder einem bevorstehenden Datenframe wartet es weiter. Zwischen `W` und den folgenden Datenframes hat der Master mindestens 30 ms Vorrang, beim XIAO 50 ms. Die genauen Fenster stehen im [Vertrag](../../docus/protocol_contract.md#3-timing-und-buszugriff).

## Einstellungen und Aktoren

Mit `od_term.exe 8 12` sind bei Werkseinstellungen auch die folgenden Beispiele möglich. Für die [User-Parameter](../../docus/opendomus_user_einstellungen_kommando_u.md) und den Demo-Kanal 3 gilt `U2`. Bei Adresse 0 liefern `?U3,123` und `?U3` beide `>0U3,123`. Bei `?` oder mehrfach belegter Kurzadresse können Antworten kollidieren. Mit der Tabulatortaste die MACs ermitteln und die Werte einzeln per MAC prüfen. Für `X` entscheidet die Anwendung je Befehl über die Prüflänge. Mit `od_term.exe 8 0` funktioniert `0XLED=1` ohne Prüffeld. Mit `od_term.exe 8 3` setzt `?XServo1=63` den simulierten Servo 1. Knoten 0 bestätigt mit `>0XServo1=63`. `0XServo1` liest ihn zurück.

| Eingabe | Verhalten |
| --- | --- |
| `0X,3,63` und danach `0X3` | [X-Beispiel](../../docus/opendomus_aktoren_kommando_x.md) für Kanal 3 setzen und abfragen, Klasse 2. Der [USB-Monitor auf COM5](../../docus/opendomus_arduino_sensoren_aktoren.md) zeigt den simulierten Stellbefehl, wenn du dort das Protokoll mit `v` aktiviert hast. Der Sketch erzeugt kein PWM-Signal. |
| `0U3,-0.125` und danach `0U3` | Koeffizient speichern und wieder lesen |

## Fehlerantworten

Das Terminal zeigt neben dem unveränderten Frame eine englische Erklärung der [Fehlernummern](../../docus/protocol_contract.md#10-fehler). `>0E,1` meldet einen erreichbaren Knoten, der das Kommando nicht kennt. `>0E,2` bedeutet, dass der Knoten die angeforderte Funktion oder den Index nicht unterstützt. Bei `>0E,20` gibt es das Register, es enthält aber noch keinen Wert. `>0E,11` weist auf zu wenige Prüfbytes hin. In der Werkseinstellung sind es mindestens 3 für Messungen und 12 für `U`. Bei `X` gelten die Regeln des Handlers.

Bei einem Datenframe nennt das Terminal zu jedem Feld der Form `Err<Nummer>` die Position und die Bedeutung. Für `>9D,,,,,Err23` erscheint zusätzlich `[Field 5: No sensor response]`. Leere Felder zählen mit. Bei fehlerhaftem Tag entfällt die Auswertung. Ein einzelner Feldfehler beendet keine Messreihe.

## Echo bei manuellen Kommandos

Nach dem Senden prüft das Terminal zuerst das Echo der gegebenenfalls gesendeten drei Nullbytes, danach jedes Byte vom `$` über das optionale Prüffeld bis einschließlich CR. Währenddessen kann man weitertippen. Zum erneuten Senden oder Starten eines Scans muss die Echoprüfung abgeschlossen sein.

| Meldung | Bedeutung |
| --- | --- |
| `[***ECHO-ERROR***]` | Ein Byte weicht ab oder ein UART-Überlauf verhindert den Vergleich. |
| `[***ECHO-TIMEOUT***]` | Das Echo fehlt ganz oder endet vorzeitig. Die Frist beträgt 500 ms zuzüglich der Übertragungsdauer des Frames bei 9.600 Baud. |

Ein korrektes Echo genügt auch dann, wenn kein Knoten antwortet. Das Terminal wiederholt fehlerhafte Kommandos nicht automatisch. Eine Echostörung allein lässt keinen eindeutigen Rückschluss auf einen Kurzschluss zu.

## Busscan

Tab startet die [Arbitrierung](../../docus/opendomus_busscan_arbitrierung.md) über den gesamten Adressraum. Die erste Anfrage ohne Prüffeld lautet

```text
$?A,0000000000000000,ffffffffffffffff<CR>
```

Das Terminal vergleicht das Echo ab dem ersten Weckbyte bis einschließlich CR byteweise. Die drei Weckbytes zählen nicht als Treffer. Ein falsches oder nach 500 ms unvollständiges Echo bricht den Scan ab. In diesem Fall die Rückleseverbindung des Adapters prüfen.

Nach dem Echo zählt jedes weitere Byte, auch `0x00`, sowie ein gemeldeter BREAK oder Framing-Fehler als Treffer. Das Terminal wartet das Pulsfenster einschließlich Reserve für USB und Windows ab (65 ms ab erkanntem Echo). Störungen können deshalb ebenfalls Treffer auslösen. Mit Esc lässt sich der Scan abbrechen.

Bei Stille entfällt der gesamte Bereich. Bei einem Treffer durchsucht das Terminal zuerst die untere und dann die obere Hälfte, jeweils einschließlich der Grenzen. Eine bestätigte einzelne MAC erscheint sofort als `Found #0123456789abcdef`. Die Liste bleibt bis zum nächsten Scan oder Programmende im Speicher. Nach einem Abbruch enthält sie nur die bisherigen Treffer. Es folgen keine automatischen Identifikationsanfragen oder Adressänderungen.

Auf einem leeren Bus genügt eine einzige Anfrage. Erwartete Abschlussmeldung an COM8 ohne Knoten ist `Scan complete: 0 node(s).` Für einen einzelnen Knoten sind 129 Anfragen erforderlich.

## Übersetzen und testen

In PowerShell aus dem Projektverzeichnis mit Visual Studio 2022 Community ausführen. Der gemeinsame BLAKE2s-Code liegt in [code/blake2s.h](../blake2s.h).

```powershell
Set-Location code\terminal
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
cl /TC /std:c17 /W4 /O2 /MT od_term.c
cl /TC /std:c17 /W4 /O2 /MT test_od_term.c
.\test_od_term.exe
```

Der Offline-Test benötigt keinen COM-Port. Er prüft unter anderem die dokumentierten Prüfsummen, unzulässige Tags, aufgeteilte Echos, Pulsereignisse und sechs simulierte MACs.

Für GCC unter Windows ist MinGW-w64 vorgesehen (ungetestet).

```text
gcc -std=c17 -Wall -Wextra -O2 od_term.c -o od_term.exe
```

Für Linux müssten COM-Zugriff, Zeitmessung und Tastaturabfrage angepasst werden.
