# ODB V0.3 — Verbindlicher Implementierungsvertrag für den OpenDomus-Bus

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

Dieser Vertrag legt das Verhalten von Master und Knoten auf der Leitung fest. Bei Widersprüchen zu Anleitungen, Beispielen oder Quelltexten gilt dieses Dokument. **Muss** bezeichnet eine Bedingung für die Interoperabilität, **darf** eine Option.

**ODB ist unabhängig von Prozessor, Betriebssystem und Programmiersprache.** Der XIAO SAMD21 mit Arduino dient als bewusst einfach gehaltene Referenzimplementierung für Knoten. Der Windows-Master bildet mit ihm das Referenzpaar. Weitere Knoten sind beispielsweise auf dem nRF54L15 mit Zephyr vorgesehen.

Für alle Plattformen gelten dieselben Regeln für elektrische Pegel, Frames, Timing und Befehlsverhalten. Die Wahl der Treiber, internen Schnittstellen, Speicherverwaltung und Schlafsteuerung bleibt der Implementierung überlassen. Puffergrößen, Messprogramme und individuelle `X`-Befehle dürfen je nach Gerät abweichen. Der Master muss die Grenzen der angeschlossenen Geräte kennen.

[Leitung](#1-leitung) · [Frames](#2-frames-und-adressen) · [Timing](#3-timing-und-buszugriff) · [Abbruch](#4-empfang-und-abbruch) · [Prüfung](#5-integrität) · [Befehle](#6-befehlssatz) · [Messung](#7-messablauf) · [X](#8-anwendungsbefehle-x) · [Suche](#9-teilnehmersuche) · [Fehler](#10-fehler) · [Referenz](#11-referenzimplementierungen) · [Prüffälle](#12-prüffälle)

**V0.3 ist die erste offizielle Version des OD-Bus-Protokolls.** Der `X`-Handler entscheidet pro Funktion über die Mindestprüflänge. Nach `W` und zwischen automatischen Datenframes erhält der Master ein Sendefenster. Eine neue passende Anfrage ersetzt den laufenden Messauftrag. `T` dient dem reinen Abbruch. `I1` meldet `P0.3`. Die Firmwarekennung in `I0` bleibt unabhängig davon.

## 1. Leitung

* Ein gemeinsamer Datenleiter ODB mit gemeinsamer Masse GND, optional eine separate Versorgungsader. Eindraht-Halbduplex, Wired-OR, genau ein zentraler Pull-down. Sender treiben nur HIGH aktiv und geben für LOW die Leitung frei. Inaktive und unversorgte Teilnehmer dürfen die Leitung weder blockieren noch rückspeisen.
* **9.600 Baud, 8N1**, asynchron, ein Startbit, acht Datenbits mit dem niederwertigsten Bit zuerst, keine Parität, ein Stoppbit, keine Flusssteuerung. Ein Bit dauert etwa 104,167 µs. Eine Zeichenzeit `Tz = 10 / 9600 s` beträgt etwa 1,041667 ms. Der UART ist gegenüber ODB invertiert.
* Maßgeblich ist die Spannung am Empfänger gegen lokale Masse zum Abtastzeitpunkt. Für das Standardprofil gelten die folgenden Bereiche.

| ODB | UART | Bedeutung |
| --- | --- | --- |
| 0 bis unter 1,0 V | 1 | Ruhe, Stoppbit, Datenbit 1 |
| 1,0 bis unter 2,5 V | undefiniert | Flanke, kein gültiger Abtastwert |
| 2,5 bis einschließlich 5,0 V | 0 | Startbit, Datenbit 0, dominanter Pegel für Pulse |

Die Topologie darf Linie, Stern, Baum oder eine Kombination sein. Pegel, Flanken und Aufwachzeiten müssen an allen Teilnehmern eingehalten werden. Für Leitungslänge, Teilnehmerzahl und Versorgung gibt es keine paketbezogene Garantie. Dimensionierung und abweichende, gemeinsam vereinbarte Pegelbänder behandelt die [Hardwarebeschreibung](opendomus_hardware_spezifikation_physical_layer.md).

Genau **ein aktiver Master** bestimmt den Verkehr. Mehrere Master müssen sich außerhalb von ODB koordinieren. Gleichzeitige Textantworten können zu [Kollisionen](#2-frames-und-adressen) führen. Bei der Arbitrierung ist die Überlagerung der Suchpulse beabsichtigt. V0.3 enthält weder Baudratenwechsel noch Binärblockmodus.

## 2. Frames und Adressen

```text
Anfrage   $<Ziel><Befehl>[@<Tag>]<CR>
Antwort   ><Kurzadresse><Antwortinhalt>[@<Tag>]<CR>
Ziel      <Kurzadresse> | #<MAC> | ?
```

Spitze Klammern stehen für Platzhalter, eckige für optionale Teile. `<CR>` ist genau ein Byte `0x0D`. Ein unmittelbar folgendes `LF` (`0x0A`) wird toleriert und gehört weder zur Prüfsumme noch zur Zeitreferenz. Sender sollen nur CR senden. Keine Anführungszeichen, Längenfelder, impliziten Leerzeichen oder abschließenden NUL-Bytes.

| Zeichen | Hex | Rolle |
| --- | --- | --- |
| `$` | 24 | Beginn jeder Masteranfrage |
| `>` | 3E | Beginn jeder Textantwort |
| `#` | 23 | Präfix der direkten MAC-Adresse |
| `?` | 3F | Alle Teilnehmer |
| `,` | 2C | Feldtrenner, sofern vom Befehl definiert |
| `@` | 40 | Einleitung des einzigen Prüffelds |

1. Kurzadresse dezimal `0` bis `255`. Werkseitig `0`, regulär eindeutig `1` bis `255`. Nur die vollständige Adresse zählt. `$12I` gilt nie für `1`. Eine MAC besteht aus genau 16 kleinen Hexziffern `0–9a–f`, einschließlich führender Nullen. Sie ist dauerhaft, 64 Bit breit und muss auf dem jeweiligen Bus eindeutig sein.
2. Nach dem Ziel beginnt der Befehl unmittelbar mit `A` bis `Z`. Der erste Buchstabe wählt die Befehlsfamilie. Der Befehl darf mehrere Zeichen umfassen, etwa `I2`, `M9`, `R2,999` oder `XServo1=63`. Keine allgemeine Zerlegung an Ziffern, Komma, Gleichheitszeichen oder Leerraum. Groß- und Kleinschreibung sind relevant.
3. Befehle und Antwortinhalte bestehen aus druckbarem ASCII `0x20–0x7E` ohne `$`, `>` und `@`. Es gibt keine Escape-Sequenzen. In definierten ganzzahligen Steuerfeldern sind nur Dezimalziffern ohne Vorzeichen und ohne führende Nullen zulässig, außer dem Wert `0` selbst. Messwerte und freie Texte folgen den jeweiligen Feldregeln.
4. Antworten tragen immer die **aktuelle Kurzadresse**, auch nach `#` und `?`. Bei erfolgreichem `U0`-Wechsel gilt bereits die neue, bei einem Fehler die alte Adresse. Kein `?`, `#` oder `*` als Antwortadresse.
5. `?` adressiert alle Knoten. Jeder angesprochene Knoten beantwortet implementierte Befehle nach denselben Regeln wie bei seiner Kurzadresse oder MAC. Ausnahmen sind die stille Messung `S` und die Arbitrierung `?A`. `*` ist keine Zieladresse.

**Kollisionen.** Bei `?` oder mehrfach vergebener Kurzadresse können sich Textantworten überlagern. Eine lesbare Antwort bestätigt dann nicht, dass alle Knoten den Befehl ausgeführt haben. Für eine eindeutige Zuordnung nach Busruhe die [Arbitrierung mit `?A`](#9-teilnehmersuche) verwenden, jeden Knoten über `#<MAC>` einzeln abfragen und bei Bedarf mit `U0` eindeutige Kurzadressen vergeben. Bei unklarer Schreibbestätigung den gespeicherten Wert je MAC prüfen.

## 3. Timing und Buszugriff

### Legende

| Kürzel | Bedeutung | Funktion |
| --- | --- | --- |
| `W` | Wait | Der Knoten kündigt die Anzahl der Werte und die Messdauer in Millisekunden an. |
| `T` | Terminate | Der Master stoppt eine Messung oder Messreihe. Jeder angesprochene Knoten bestätigt mit `T`. |
| `E` | Error | Der Knoten meldet einen Fehler mit Fehlernummer. |
| `M` | Measure | Der Master startet eine Einzelmessung mit automatischer Datenausgabe. |
| `R` | Repeat | Der Master startet eine Messreihe mit der angegebenen Zahl zusätzlicher Wiederholungen. |
| `D` | Data | Der Master ruft gespeicherte Messwerte ab oder der Knoten liefert Messwerte. |
| `Dk` | Data mit Countdown | Der Knoten liefert einen Datensatz. `k` zählt die noch ausstehenden Messungen. |
| `Tz` | Zeichenzeit | Übertragungsdauer eines Zeichens, bei 9.600 Baud und 8N1 etwa 1,042 ms. |

**Beispiel einer Messreihe** mit zwei Werten pro Messung. Prüffeld und abschließendes CR sind zur besseren Lesbarkeit ausgeblendet.

```text
$0R,2         → Knoten 0 soll einmal messen und zweimal wiederholen.
>0W,2,900     → Zwei Werte pro Messung, jeweils etwa 900 ms Messdauer.
>0D2,21.4,53  → Erster Datensatz, noch zwei Messungen.
>0D1,21.5,53  → Zweiter Datensatz, noch eine Messung.
>0D0,21.6,54  → Letzter Datensatz, Messreihe beendet.
```

### Zeitgrenzen

Zeitnull ist jeweils **das Ende des Stoppbits des betreffenden CR auf der Leitung**. Die nächste Übertragung beginnt mit dem Startbit des ersten Bytes. Eine Weckfolge zählt dabei bereits als Übertragung. Der Sender gibt die Leitung mit dem letzten Stoppbit frei. Die Sendepausen regeln die nächste Belegung. Ein Treiber darf während der Pause keinen dominanten Pegel halten.

| Ereignis | Verbindliche Regel | Referenzpaar bei 9.600 Baud |
| --- | --- | --- |
| Unmittelbare Textantwort, auch `W`, `T` und `E` | Beginn 3 bis 100 Tz nach Anfrage-CR | ab ca. 5,5 ms, reguläres Fenster 3,125 bis 104,167 ms |
| `M` ohne `W` | Beginn von `D` ab 3 Tz und vor 300 ms | Programm 9 nach ca. 100 ms |
| Neue Masterübertragung | **mindestens 15 ms** Ruhe nach dem letzten CR, laufende Antwort und reservierte Antwortfenster beachten | 16 ms ab letzter beobachteter Aktivität, auch nach Echo, beim Öffnen und vor Scans |
| `W` → automatisches `D` oder `Dk` → nächstes `D` | **mindestens 30 ms** Ruhe ab vorherigem Antwort-CR, auch bei sofort fertiger Messung | XIAO wartet 50 ms für USB- und Zeitreserve |
| Teilframe ohne weitere Bytes | nach 30 Tz verwerfen, wieder synchronisieren | XIAO 31,25 ms, Windows 48 ms Empfangstoleranz für USB |
| Inaktivität bis zum Schlaf | 30 bis 100 Tz, nur ohne ausstehende Arbeit | XIAO 31,25 ms |
| Scanpuls | frühestens nach 5 ms, 30 ms HIGH, Ende spätestens nach 100 Tz | XIAO etwa 5,5 bis 35,5 ms, Terminal beobachtet 65 ms ab Echoende |

**Die Ruhezeit allein erteilt keine Sendefreigabe.** Nach einer Anfrage mit erwarteter unmittelbarer Antwort wartet der Master auf deren CR oder den Ablauf des Antwortfensters einschließlich Übertragungs- und Empfangsreserve. Ein begonnenes Telegramm wird bis CR oder zum Teilframe-Timeout empfangen, auch wenn seine Gesamtdauer 100 Tz überschreitet. Bei einer stillen Anfrage zählt ihr eigenes CR. Die Scanfenster gelten auch ohne Treffer.

**Vorrang bei Folgeframes.** Nach `W` und nach jedem `Dk` mit `k > 0` kann der Master den Auftrag übernehmen. Bei sicher wachem Ziel soll er `$` zwischen 15 und 25 ms nach dem letzten CR beginnen. Der Anfang muss rechtzeitig erkennbar sein. Der vollständige Befehl darf über die 30 ms hinausreichen. Jeder Knoten überwacht weiter den UART. Bei neuer Aktivität verschiebt er die automatische Ausgabe, bis wieder mindestens 30 ms Ruhe herrschen. Ein unmittelbar ausgelöster Antwortframe auf den neuen Befehl folgt dem regulären Antwortfenster. Messdauer und Sendepause laufen parallel.

```text
Ende W oder Dk       0          15       25    30                50 ms
Master               |-- Ruhe --|-- $ ----|                      |
Knoten ohne Anfrage  |------- empfangen -------| frühestens D     | XIAO ab hier
Knoten mit Anfrage   |---------- $ Ziel Befehl ... CR |-- Antwortfenster
```

Der Master darf vor einem erwarteten Datenframe auch später übernehmen, wenn dessen frühester Beginn und die Latenzen ausreichend Abstand lassen. Bei Unsicherheit wartet er das nächste CR ab. Während einer automatischen Serie darf er keine zweite konkurrierende automatische Ausgabe starten. Fremde Anfragen beenden die Serie des ersten Knotens nicht. Die Koordination bleibt beim Master.

**Wecken.** Bei sicher wachem Empfänger genügt `$`. Sonst sendet der Master vorab Nullbytes (`0x00`). Die erste Flanke muss den Knoten rechtzeitig wecken. Bei kontinuierlicher Folge muss die Zahl der Zeichenzeiten mindestens die längste Aufwachzeit mit Reserve abdecken. Eine zusätzliche Pause muss kürzer als die kürzeste Einschlafzeit bleiben. Die Weckbytes liegen außerhalb des Textframes. Die Referenz verwendet drei Nullbytes (3,125 ms) und rund 10 ms Pause bis `$`. Diese 10 ms sind die Weckpause. Der Mindestabstand zwischen Übertragungen gilt separat.

## 4. Empfang und Abbruch

| Eingang am wachen Knoten | Verarbeitung |
| --- | --- |
| Ohne begonnenen Frame | Auf `$` warten. Fremde Antworten und Weckbytes nur als Aktivität berücksichtigen. |
| `$` in beliebigem Empfangszustand | Teilframe verwerfen, mit diesem `$` neu beginnen. Automatisches Senden zurückstellen. |
| Adresse | Eigene Kurzadresse bis zum ersten Großbuchstaben, eigene MAC in voller Länge oder `?` akzeptieren. Fremde und ungültige Adressen verwerfen. |
| Vor CR | Bei `>`, unzulässigen Bytes, UART-Fehler, Überlauf oder Teilframe-Timeout verwerfen. Beim nächsten `$` sofort neu beginnen. |
| CR | Vollständigen Rahmen einschließlich Befehlsanfang prüfen, vorhandenen Tag verifizieren. Nur bei Erfolg den alten Auftrag abbrechen und den neuen Befehl auswerten. |

Der **Abbruch** verwirft die laufende Wandlung und alle ausstehenden automatischen Sendungen von `M`, `R` oder `S`. Der zuletzt vollständig abgeschlossene Datensatz bleibt erhalten. Es gibt kein nachträgliches `D0` und keine separate Abbruchmeldung. Ein Messstart beginnt neu. Auch `D`, `I` oder `X` übernehmen den Bus. Ein zu frühes `D` liefert daher den vorherigen Datensatz oder `E,20`. Der Knoten muss bei laufender Messung und in Sendepausen empfangsbereit bleiben.

Die Übernahme geschieht **nach erfolgreicher Rahmen- und Tagprüfung, vor der funktionsspezifischen Mindestlänge und Parameterprüfung**. Auch ein unbekannter Befehl oder ein korrekt übertragenes Kommando mit zu wenigen Prüfbytes beendet den bisherigen Messauftrag. Die abgelehnte Funktion wird nicht ausgeführt. Ein einzelnes `$`, eine unvollständige Adresse, ein defekter Tag oder ein fremdes Ziel stoppen keinen Auftrag. Ein fehlerhafter Tag kann `E,10` auslösen. Die alte Serie läuft dann nach der Ruhezeit weiter. Ein Broadcast betrifft alle empfangenden Knoten, auch wenn die neue Funktion still bleibt oder bei `?A` nur ein Teil der Knoten pulst.

**Reiner Stopp.** `$<Ziel>T[@<Tag>]<CR>` ohne Parameter beendet den Auftrag. Jeder angesprochene Knoten bestätigt mit `><Kurzadresse>T[@<Tag>]<CR>`, auch bei `?T` und im Leerlauf. Zusätzliche Zeichen nach `T` ergeben `E,12`. Der Stopp betrifft Messung und periodische Ausgabe. Für eine physische Aktorbewegung muss die Anwendung eine eigene Funktion definieren.

## 5. Integrität

`b` bezeichnet die Zahl der **BLAKE2s-Ausgabebytes vor der Textkodierung**. Zulässig sind `b = 0` ohne Prüffeld oder `b = 2…16` mit Prüffeld. `1` ist als Konfigurationswert möglich und verlangt praktisch mindestens zwei Prüfbytes.

| Funktion | Mindestlänge der Anfrage | XIAO ab Werk |
| --- | --- | ---: |
| `I` einschließlich Unterbefehlen, `?A`, `T` | Klasse 0 | 0 |
| `M`, `R`, `S`, `D` | Klasse 1, aktuelles `U1` | 3 |
| `U` lesen | Klasse 2, aktuelles `U2` | 12 |
| `U` schreiben | `max(2, U2)` vor der Änderung | 12 |
| `X` | Anwendung entscheidet je Funktion, Zugriff und Zielart | 0, 3 oder 12 in der Demo |

**Berechnung und Verifikation**

1. Bei `b = 0` entfallen `@` und Tag vollständig. Andernfalls BLAKE2s ohne Schlüssel mit der Ausgabelänge `b` initialisieren. Standardparameter für sequenzielle Verarbeitung, kein Salt, keine Personalisierung. Die Ausgabe eines längeren Hashs abzuschneiden ist unzulässig.
2. Exakt die übertragenen ASCII-Bytes ab `$` bzw. `>` einschließlich bis unmittelbar vor `@` verarbeiten. Keine Normalisierung. Wecken, `@`, Tag, CR, LF und interne Stringterminatoren zählen nicht mit.
3. Ergebnis in Bytefolge als Standard-Base64 mit dem Alphabet `A–Z a–z 0–9 + /` ohne Leerraum und ohne `=` kodieren. Zeichenanzahl `n = ceil(4b/3)`. Die Abbildung für `b = 2…16` ist der Reihe nach `3,4,6,7,8,10,11,12,14,15,16,18,19,20,22`.
4. Empfänger verwerfen leere oder mehrfache Prüffelder still. Für einen nichtleeren einzelnen Tag gilt `b = floor(3n/4)`. Bei `n mod 4 = 1`, fremden Zeichen, unzulässiger Bytezahl oder gesetzten ungenutzten Bits ist der Tag nicht dekodierbar. Bei Rest 2 müssen die unteren vier Bits, bei Rest 3 die unteren zwei Bits des letzten Base64-Wertes null sein. Alle Bytes prüfen. Ein Vergleich mit dem vollständig neu berechneten kanonischen Tag ist gleichwertig.
5. Fehlerhafte Prüffelder dürfen niemals als `b = 0` an die Anwendung gelangen. Bei falschem oder nicht dekodierbarem Tag gilt `E,10`, bei Unterschreiten der benötigten Länge `E,11`. Ausnahmen für stille Anfragen stehen in Abschnitt 10.

Jede Antwort einschließlich `W`, jedes automatisch gesendete `D` und jeder Fehlerframe erhält eine eigene Prüfsumme. Ohne Anfragetag bleibt die Antwort ungetaggt. Mit Tag muss die Antwort mindestens dessen Prüflänge und eine etwa konfigurierte Antwortmindestlänge erreichen. Bei nicht dekodierbarem Tag gilt die vereinbarte Fehlerprüflänge. Der XIAO verwendet exakt die dekodierbare Anfragelänge, sonst bei `E,10` drei Bytes. Ein späterer Einzelabruf bestimmt seine eigene Prüflänge.

**Grenze des Verfahrens.** Die Prüflänge steuert die Erkennung von Übertragungsfehlern. Ohne Schlüssel gibt es weder Absenderauthentifizierung noch Schutz gegen das erneute Senden eines gültigen Frames. Für gefährliche Aktionen muss die Anwendung zusätzliche Freigaben vorsehen.

## 6. Befehlssatz

Die Tabellen zeigen jeweils den Teil zwischen Adresse und Prüffeld bzw. CR. `[n]` bedeutet eine optionale einzelne Programmziffer, `k` eine Anzahl. Jeder Knoten muss mindestens `U0` zum Lesen und Ändern seiner Kurzadresse unterstützen. `W` und `E` sind ausschließlich Antworten.

**Antwortpflicht.** Jeder Knoten muss auf eine vollständig gerahmte Anfrage zu einem implementierten Befehl mit der vorgesehenen Antwort oder einem [Fehler `E`](#10-fehler) reagieren. Das gilt für die eigene Kurzadresse, die eigene MAC und `?`. Nur `S` bleibt immer still und `?A` verwendet ausschließlich den Suchpuls. Bei einer nicht implementierten Befehlsfamilie darf der Knoten schweigen, etwa bei `R` ohne Serienfunktion. Die XIAO-Sketches melden in diesem Fall bei Kurzadresse oder MAC `E,1` und schweigen bei `?`. Ein nicht unterstützter Index innerhalb einer implementierten Familie ergibt `E,2`, außer beim stillen `S`.

| Anfrage | Erfolgsantwort je Knoten (auch bei `?`) |
| --- | --- |
| `I` oder `I0` | `I0,<Beschreibung>,<Firmware>` |
| `I1` | `I1,<MAC>,P0.3` |
| `I2` | `I2,<U1>,<U2>` |
| `U<i>` | `U<i>,<gespeicherter Wert>` |
| `U<i>,<Wert>` | `U<i>,<gespeicherter Wert>` nach erfolgreichem Schreiben |
| `M[n]` | optional `W`, dann `D,<Daten>` |
| `R[n],k` | einmal `W`, dann `Dk,<Daten>` bis `D0,<Daten>` |
| `S[n]` | keine, auch bei Fehlern |
| `D` oder `D0` | `D,<Daten>` bzw. `D0,<Daten>` |
| `T` | `T` auch im Leerlauf |
| `X<Text>` | `X<Antworttext>` |
| `A,<low>,<high>` | nur als `?A` definiert, gemeinsamer Puls bei Treffer |

### Identifikation

`I0` enthält zwei durch Komma getrennte Felder ohne interne Kommas. Der XIAO meldet `I0,XIAO-SAMD21-ODB,V0.3`. `I1` enthält die MAC ohne `#` und die Protokollversion als `P<Hauptversion>.<Nebenversion>`. `I2` liefert die beiden aktuellen Mindestlängen als Dezimalwerte. Die Adresse im Antwortkopf gibt zugleich `U0` an. `I3` bis `I9` sind reserviert (`E,2`). Andere Zusätze wie `I10` ergeben `E,12`.

### Nichtflüchtige Parameter

Das erste Komma nach dem Index unterscheidet Schreiben von Lesen. Der gesamte Rest vor dem Prüffeld ist ein einzelner Wert einschließlich weiterer Kommas und Leerzeichen. Nach erfolgreicher dauerhafter Speicherung liefert der Knoten denselben Index und Wert wie beim Lesen. So ergeben `?U3,123` und das folgende `?U3` bei Adresse 0 jeweils `>0U3,123` (Prüffelder und CR hier weggelassen). Identische Werte werden ohne erneutes Schreiben bestätigt. Bei Fehler bleibt der alte Wert wirksam. Eine neue Prüflänge gilt ab der nächsten Anfrage.

| Parameter | Bedeutung | XIAO |
| --- | --- | --- |
| `U0` | Pflichtfeld, Kurzadresse `0…255` | `0` |
| `U1` | Mindestlänge Klasse 1, `0…16` | `3` |
| `U2` | Mindestlänge Klasse 2, `0…16` | `12` |
| `U3` bis `U19` | gerätespezifische Texte, auch leer | 0 bis 32 ASCII-Zeichen, zunächst leer |

Der XIAO akzeptiert Indizes `0…65535`. Ab 20 gilt `E,2`, bei Syntaxfehler oder größerer Zahl `E,12`. Beim Testsketch löscht `U3,` den Text. Der [1-Wire-Sketch](../code/arduino/xiao_samd21_1wire/README.md) verwendet `U3` und `U4` als numerische Masken und lehnt leere Werte dafür ab. `U0,`, `U1,` und `U2,` sind ungültig. Ein Broadcast-Schreibzugriff kann mehrere Teilnehmer gleich konfigurieren. Bei doppelten Kurzadressen über `#<MAC>U0,<neue Adresse>` einzeln adressieren und anschließend `I1` prüfen.

## 7. Messablauf

Programme `0…9`, ohne Ziffer Programm 0. Der Knoten hält **einen flüchtigen Datensatz** für alle Programme. Jede abgeschlossene Messung ersetzt ihn vollständig. Neustart leert ihn. Die Programmauswahl wird im Datenframe nicht mitgesendet.

* **Ankündigung** `W,<Anzahl>,<Millisekunden>`. Beide Felder sind dezimal. Anzahl 1 bis 10, Dauer ungefährer Zeitbedarf einer einzelnen Wandlung ab Anfrage-CR bzw. ab vorherigem Daten-CR. Die Übertragung des Ergebnisses kommt hinzu. Die früheste automatische Folgeausgabe ist durch Abschnitt 3 begrenzt, auch wenn `W` eine kürzere Messdauer nennt.
* **Einmalig** `M[n]`. Ergebnis automatisch als `D,<Daten>` ohne Programmziffer. `W` darf nur entfallen, wenn die Ausgabe vor 300 ms beginnen kann. Andernfalls muss `W` im regulären Antwortfenster beginnen.
* **Wiederholt** `R[n],k`. `k = 0…65535` zählt die zusätzlichen Wiederholungen, insgesamt `k + 1` Messungen. Immer genau ein `W`, auch bei `k = 0`. Der erste Datenframe trägt `Dk`. Nach dessen CR beginnt bei positivem Zähler die nächste Wandlung. Pro Datensatz um eins vermindern. `D0` beendet die Serie. Kein weiteres `W`. `R2,2` erzeugt `W`, `D2`, `D1`, `D0`.
* **Still** `S[n]`. Keine Text- oder Pulsantwort, auch bei Fehlern. `?S2` kann mehrere Knoten parallel starten. Vor einem Abruf die volle jeweilige Messzeit abwarten. Andere Adressen bleiben nutzbar.
* **Lesen** `D` und `D0` lesen denselben letzten fertigen Satz beliebig oft. Die Antwort übernimmt die angefragte Form. Ohne Ergebnis gilt `E,20`. `D1` bis `D9` als Anfrage bezeichnen nicht unterstützte Register (`E,2`). `D10` als Anfrage ist ein Syntaxfehler, als automatischer Countdown bei `R` zulässig.
* **Daten** umfassen ein bis zehn durch Kommas getrennte ASCII-Felder ohne interne Kommas. Dezimaltrennzeichen ist der Punkt. Leere Felder zählen mit. `D,,43.7` enthält zwei Felder. Bei ausschließlich leeren Werten darf `D,` für eine bekannte Feldzahl stehen. Bei Programmen mit fester Kanalzuordnung und verkürzter Ausgabe zählt jedes Feld bis einschließlich des höchsten aktivierten Kanals. Deaktivierte Positionen davor bleiben leer. `W` nennt die tatsächliche Feldzahl. [Fehler eines einzelnen Kanals](#10-fehler) belegen genau sein Feld.

## 8. Anwendungsbefehle X

`X` ist der Namensraum für **alle individuellen Funktionen**. Die Anwendung erhält die verifizierte Anzahl der Prüfbytes, den vollständigen Text ab dem ersten Zeichen hinter `X` bis vor `@` oder CR und die Information, ob ein Broadcast vorliegt. Ein leerer Text ist zulässig. Keine Ziffer, kein Komma und kein Leerzeichen werden entfernt.

Die Anwendung bestimmt die erforderliche Prüflänge pro Funktion. Sie muss vor einer Zustandsänderung Zielart, Prüflänge, Syntax und Wertebereich prüfen. Sie bestätigt mit `X` oder meldet mit `E` einen Fehler, auch wenn sie eine Funktion bei `?` ablehnt. Nutzdaten unterliegen Abschnitt 2.

### Beispiel der Arduino-Referenzimplementierung

Auf dem XIAO hat der Handler folgende C++-Signatur.

```cpp
unsigned handleX(size_t bytes, const char *payload, bool broadcast,
                 char *out, size_t capacity);
```

Der Handler kann die Mindestprüflänge aus `settings.read(1)` oder `settings.read(2)` lesen. Bei Erfolg schreibt er die Antwort ohne `X` und mit abschließendem NUL nach `out`. Rückgabe `0` löst eine Bestätigung aus, eine positive Fehlernummer erzeugt `E`. Der Buscode ergänzt Adresse, `X` bzw. `E`, optionalen Tag und CR.

| Demo im XIAO | Mindestlänge für Lesen und Setzen | Antwort und Zielart |
| --- | --- | --- |
| `XLED`, `XLED=0`, `XLED=1` | 0 | `XLED=<0 oder 1>`, Broadcast akzeptiert |
| `XServo1`, `XServo1=63` | `U1`, ab Werk 3 | `XServo1=<0…100>`, Broadcast akzeptiert |
| `X3`, `X,3`, `X 3`, jeweils optional `,<0…100>` | `max(2,U2)`, ab Werk 12 | `X,3,<Wert>`, bei `?` Ablehnung mit `E,2` |

Alle drei Zustände sind unabhängig, starten mit null und bleiben im RAM. Es gibt keine PWM- oder GPIO-Ausgabe. `$?XServo1=63@LY0/<CR>` ruft `handleX(3, "Servo1=63", true, out, capacity)` auf. Bei `U1=3` speichert der XIAO 63 und bestätigt mit `XServo1=63`. Bei `U1=6` meldet er `E,11` und lässt den Wert unverändert.

## 9. Teilnehmersuche

`$?A,<low>,<high>[@<Tag>]<CR>` verwendet zwei MACs ohne `#`. Beide Grenzen sind eingeschlossen. `low ≤ high`. Außerhalb des Intervalls, bei falschem Format oder Prüffehler bleibt der Knoten still. Ein Treffer erzeugt den Puls aus Abschnitt 3, ohne `>`, Tag oder CR. Dazu TX auf LOW ziehen, sodass ODB HIGH wird. Der Master erkennt am invertierten RX einen BREAK. Mehrere Treffer erscheinen als ein gemeinsames Signal.

1. Vollbereich `0000000000000000` bis `ffffffffffffffff` prüfen. Masterecho einschließlich Weckbytes vollständig abtrennen.
2. Für das vereinbarte Pulsfenster auf Aktivität achten. Bei Stille den Bereich überspringen. Ein Treffer bei gleichen Grenzen identifiziert genau eine MAC.
3. Sonst mit vorzeichenlosen 64-Bit-Werten `mid = low + (high - low) / 2` ganzzahlig bilden. Erst `[low, mid]`, dann `[mid + 1, high]` prüfen. Der leere Bus braucht eine Anfrage, ein einziger Knoten 129. Anschließend kann der Master einzelne MACs abfragen und Kurzadressen vergeben.

Die XIAO-Sketches implementieren weder `K` (Alarmabfrage) noch `Q` (Stummschaltung). Beide Buchstaben sind für mögliche Erweiterungen vorgesehen. Die Bereichssuche benötigt sie nicht. Der XIAO meldet bei einzeln adressiertem `A`, `K` oder `Q` jeweils `E,1` und ignoriert `?K` und `?Q` nach der Auftragsübernahme.

## 10. Fehler

Lehnt ein Knoten einen vollständig gerahmten Befehl mit Antwortpflicht ab, sendet er auch bei `?` genau einen Frame `><Kurzadresse>E,<Nummer>[@<Tag>]<CR>`. Positive Dezimalzahl ohne Vorzeichen oder führende Null. Bei `S`, `?A`, unsicherer Rahmung und fremden Adressen keine Fehlerantwort. Prüfreihenfolge gemäß Abschnitt 4 und 5. Die erste zutreffende Ablehnung beendet die Bearbeitung des neuen Befehls.

| Nummer | Bedeutung |
| ---: | --- |
| 1 | Unbekannter oder nicht implementierter Befehl |
| 2 | Nicht unterstütztes Unterkommando, Programm, Register, Kanal oder Parameter |
| 3–9 | Frei für neue Fehler |
| 10 | Falscher oder nicht dekodierbarer einzelner Tag |
| 11 | Tag fehlt oder korrekter Tag ist zu kurz |
| 12 | Syntax, Wert oder Anwendungsantwort ungültig |
| 13 | Speicherung oder Rücklesekontrolle fehlgeschlagen |
| 14–19 | Frei für neue Fehler |
| 20 | Messregister vorhanden, noch kein Ergebnis |
| 21 | Gerät beschäftigt. Der XIAO V0.3 bricht den bisherigen Messauftrag ab. |
| 22 | Freigegebene Datenleitung bleibt LOW. Kurzschluss nach GND oder fehlender Pull-up möglich |
| 23 | Sensor antwortet nicht, etwa bei fehlendem Präsenzimpuls |
| 24 | Messwert oberhalb des zulässigen Bereichs |
| 25 | Messwert unterhalb des zulässigen Bereichs |
| 26 | Zeitüberschreitung bei der Messung |
| 27 | Prüfsumme der Sensordaten falsch, einschließlich der Sensoradresse |
| 28 | Treiberfehler, etwa bei der Initialisierung |
| 29 | Sensortyp unbekannt oder anders als konfiguriert |
| 30 | Sensordaten ungültig oder widersprüchlich |
| 31 | Sensorkonfiguration oder Betriebsart nicht unterstützt |
| 32 | Versorgungsspannung außerhalb des zulässigen Bereichs |
| 33 | Erforderliche Kalibrierung fehlt oder ist ungültig |
| 34 | Sensor meldet einen internen Fehler |
| 35 | Messwert veraltet, etwa nach Überschreiten des zulässigen Datenalters |
| ab 36 | Frei für neue Fehler, etwa weitere Messfehler |

**Vergabe.** Freie Nummern sind keinem bestimmten Zweck vorbehalten. Das Protokoll legt keine obere Grenze für Fehlernummern fest. Knoten dürfen eine neue Nummer erst senden, wenn ihre Bedeutung in dieser Tabelle festgelegt ist. Für `E,<Nummer>` und `Err<Nummer>` gilt dieselbe [Nummernliste](../code/opendomus_errors.h). Die `0` steht intern für Erfolg (`OD_OK`) und darf nie als Fehlernummer gesendet werden.

### Fehler einzelner Messfelder

Bei einem Fehler in einem Messfeld steht dort `Err` unmittelbar gefolgt von der positiven Dezimalzahl ohne Vorzeichen und führende Nullen. Das Feld endet am nächsten Komma, am Tag oder am CR. Beispiel für einen ungültigen Parameter ist `E,12` für die gesamte Anfrage oder `Err12` für ein betroffenes Feld. Nummer 10 betrifft den ODB-Tag, Nummer 27 die Datenübertragung zwischen Sensor und Knoten.

Ein Datensatz mit Feldfehlern gilt als abgeschlossen, auch wenn jedes aktive Feld einen Fehler meldet. Der Knoten speichert ihn wie andere Messwerte. Die Serie `R` läuft weiter. Bei `S` bleiben auch diese Fehler bis zum Abruf mit `D` oder `D0` still. Ein deaktivierter Kanal ist kein Fehler. Der Master soll unbekannte Nummern unverändert anzeigen. Bisherige freie Texte wie `Err` oder `ErrSensor` bleiben zulässige Feldinhalte ohne zugeordnete Nummer.

Beim [1-Wire-Knoten](../code/arduino/xiao_samd21_1wire/README.md) mit `U3=16` kündigt `>9W,5,900` fünf Felder an. `>9D,,,,,18.188` enthält vier leere Felder und die Temperatur von OW5. Fehlt bei intaktem Pull-up der Präsenzimpuls, lautet derselbe Satz `>9D,,,,,Err23`. Prüffeld und CR sind hier weggelassen.

## 11. Referenzimplementierungen

### Referenzknoten auf dem XIAO SAMD21 mit Arduino

[Sketch](../code/arduino/xiao_samd21_test/xiao_samd21_test.ino) · [Parser](../code/arduino/xiao_samd21_test/OdNode.h) · [Messablauf](../code/arduino/xiao_samd21_test/Measurements.h) · [Anwendung](../code/arduino/xiao_samd21_test/UserX.h) · [Speicher](../code/arduino/xiao_samd21_test/Settings.cpp)

* D6/TX und D7/RX an SERCOM4. Empfang byteweise mit UART-Statusprüfung. Der Knoten liest sein Sendeecho zurück und wartet bis zum Ende des letzten Stoppbits. Bei Scanpulsen wird TX vorübergehend als GPIO betrieben und der eigene BREAK verworfen. Zeitvergleiche verwenden vorzeichenlose Differenzen mit Überlauf.
* Die MAC entsteht aus den vier 32-Bit-Wörtern an `0x0080A00C`, `0x0080A040`, `0x0080A044` und `0x0080A048` in dieser Reihenfolge, je Wort höchstwertiges Byte zuerst. BLAKE2s mit acht Ausgabebytes über diese 16 Binärbytes berechnen. Jedes Ergebnisbyte mit zwei kleinen Hexziffern ausgeben. Vor Vergabe von Kurzadressen Eindeutigkeit im Netz prüfen.
* Die Referenz setzt vor automatischem `D` stets 50 ms Busruhe voraus, auch bei direktem `M`. `S` benötigt keine Sendezeit. Der Knoten arbeitet ohne blockierende Messwartezeit. Bei `R` beginnt der nächste Schritt nach TX-Abschluss. Bei Abbruch entfällt das Abholen der laufenden Wandlung. Externe Sensoren können intern weiterarbeiten.
* Programme 0 bis 8 liefern nach etwa 900 ms acht simulierte Werte, Programm 9 nach etwa 100 ms. Bereich −20.000 bis 99.999 mit drei Nachkommastellen. Optionale Hardwareprogramme ersetzen Programm 1 (A0 und D1, 10 ms), 2 (Impulszähler D2, 10 ms) oder 3 (DS18B20 D3, 800 ms). Bei falscher Feldzahl, Überlänge oder reservierten Zeichen liefert der Sketch die angekündigte Anzahl `Err`-Felder.
* Zwei getrennt löschbare, je 768 Byte große Flashbereiche speichern abwechselnd Formatkennung `0x4F440001`, Generation (je 32 Bit), 20 nullterminierte Felder zu 33 Byte und CRC-32 über die vorangehenden Bytes (reflektiert `0xEDB88320`, Start und abschließendes XOR `0xFFFFFFFF`). Neueste gültige Generation per vorzeichenbehafteter Differenz auswählen. Ungültige Werte durch Werkseinstellungen ersetzen. Inaktive Bank löschen, schreiben und vollständig zurücklesen, erst bei Übereinstimmung umschalten. Firmware-Upload kann die Banken zurücksetzen.
* USB-Diagnose separat über 115.200 Baud. Standard mit USB simuliert Schlaf. Ohne USB-Konfiguration nach fünf Sekunden bzw. im Produktionsmodus STANDBY, Aufwachen über asynchronen LOW-Interrupt an D7. Eine offene Messung, ausstehende Antwort oder ein aktiver Impulszähler hält den benötigten Takt am Laufen. Diagnose und Tasten stehen in der [Sketch-Anleitung](../code/arduino/xiao_samd21_test/README.md).

### Längengrenzen

Es gilt jeweils die kleinere Grenze der beiden Kommunikationspartner. **Auf der Leitung** zählen Startzeichen, Adresse, kompletter Befehl, optional `1 + ceil(4b/3)` Prüfzeichen und ein CR. Weckbytes und interne NUL-Zeichen zählen separat.

| Bereich | Grenze |
| --- | --- |
| XIAO RX | 224 Byte RAM, maximal 223 Zeichen vor CR einschließlich `$`, CR wird direkt verarbeitet |
| XIAO TX | 224 Byte RAM, maximal 223 Byte auf der Leitung einschließlich CR, ein internes NUL |
| `X`-Antworttext im XIAO | 194 Zeichen plus internes NUL, Reserve für `>255X` und längsten Tag |
| Datensatz im XIAO | 224 Byte RAM, maximal 188 Nutzzeichen einschließlich Trennkommas, Reserve für `>255D65535,` und längsten Tag |
| Windows-Eingabe | 1.024 Zeichen ab Ziel, mit längstem Tag maximal 1.049 Byte auf der Leitung. RX-Puffer 1.050 Byte einschließlich internem NUL |

Für einen XIAO bleiben bei zwölf Prüfbytes `224 − 1 − 17 − 1 = 205` Zeichen für Ziel und Befehl zusammen. Ein zu langer Frame darf niemals als gekürzter Befehl ausgeführt werden.

### Windows-Master

[Quelltext](../code/terminal/od_term.c) · [Bedienung](../code/terminal/od_term_de.md)

* `od_term <COM-Nummer> [Prüfbytes]`, Standard 0, sonst 2 bis 16. DTR und RTS aktiv. Das Terminal ergänzt `$`, Prüffeld und CR. Es vergleicht das erwartete Echo ab dem ersten gesendeten Byte einschließlich CR. Manuell gilt eine Frist von 500 ms zuzüglich aufgerundeter Framezeit. Ein Fehler oder Timeout wird gemeldet. Keine automatische Wiederholung.
* Beide Startzeichen synchronisieren den Master neu. Bei UART-Fehler, Überlauf oder ungültigen Bytes den Teilframe verwerfen. Ein unpassender Antworttyp, eine falsche Kurzadresse, ein falscher Tag oder eine unpassende Prüflänge bestätigen keinen Auftrag. Für MAC- und Broadcast-Anfragen ist die Antwortadresse zunächst offen. `W` bindet die Folgeframes an die antwortende Kurzadresse. Bei `R` müssen die Zähler ab dem angeforderten Wert lückenlos absteigen. Ein passendes `E` beendet die Erwartung.
* `QueryPerformanceCounter` liefert Millisekunden. Jede Empfangsaktivität setzt die 16-ms-Sperre neu. Während Echo oder Teilframe wird nichts gesendet. Bleibt die unmittelbare Antwort aus, kann nach 125 ms Ruhe die nächste Anfrage beginnen. Für die erste Antwort auf `M` oder `R` gilt 300 ms plus 500 ms Reserve, danach je angekündigte Dauer plus 500 ms ab empfangenem `W` bzw. vorherigem `Dk`. Timeout beendet das lokale Warten. Er ist keine Abbruchbestätigung.
* Bei laufendem `M` oder `R` nimmt das Terminal eine Eingabe vorab an. Zulässig sind das ursprüngliche Ziel, die bekannte Kurzadresse und Broadcast. Andere Einzelziele und Scans müssen warten, bis der Auftrag endet oder gestoppt wurde. `$` an der leeren Eingabezeile sendet ohne Enter `T` an das letzte Ziel von `M`, `R` oder `S`. Nach `?S` bedeutet das `?T`. Für ein bestimmtes Ziel kann man jederzeit den passenden Befehl wie `0T` eingeben.
* Bei Übernahme eines messenden Einzelknotens entfällt die Weckfolge. Bei `R` zuerst `W` abwarten. Bei `M` ohne bisheriges `W` nutzt das Terminal für den XIAO 25 bis 30 ms ab beobachtetem Echo, sofern keine Antwort begonnen hat. Nach `W` oder `Dk` nutzt es 16 bis 25 ms ab beobachteter Aktivität oder einen Zeitpunkt mit mehr als 80 ms Abstand zum geschätzten Folgetermin. Sonst wartet es bis zum nächsten Frame. Das setzt die Antwortzeiten des Referenzknotens voraus. Bei anderen Knoten und hohen USB-Latenzen muss der Master die Fenster entsprechend anpassen.
* Tab startet eine neue Suche, F2 zeigt die gespeicherte Liste, Esc beendet einen Scan nach dem laufenden Schritt oder verlässt das Terminal. Pro Suchschritt gilt ein Echolimit von 500 ms. Nach dem Echo zählen jedes weitere Byte, BREAK, Framing- oder Paritätsfehler als Treffer. Echofehler oder Überlauf brechen ab. Das 65-ms-Fenster reicht für den XIAO. Bei unbekanntem Pulsbeginn muss ein universeller Master die vollen 100 Tz zuzüglich Empfangsreserve abdecken. Störungen können Treffer vortäuschen.

## 12. Prüffälle

Die folgenden Sequenzen verwenden die Werkseinstellungen. `<CR>` jeweils durch ein einzelnes Byte ersetzen. Zeilen mit `$` stammen vom Master. Am einzelnen Testknoten zeigen die ersten beiden Anfragen die identische Antwort beim Schreiben und Lesen mit zwölf Prüfbytes. Der letzte Abschnitt zeigt den Stopp nach `W` vor dem ersten Datensatz.

```text
$?U3,123@09w9w0/pCzrKSnYZ<CR>
>0U3,123@hoN/xDv4008CGI1R<CR>
$?U3@L/EByW2l8zrcDNUb<CR>
>0U3,123@hoN/xDv4008CGI1R<CR>

$?XServo1=63@LY0/<CR>
>0XServo1=63@Rin2<CR>
$0XServo1@vSbY<CR>
>0XServo1=63@Rin2<CR>

$0XLED=1<CR>
>0XLED=1<CR>
$0XServo1=63<CR>
>0E,11<CR>

$0R9,2@iVaq<CR>
>0W,8,100@vwtI<CR>
$0T@UF5V<CR>
>0T@Mxk4<CR>
```

| Prüfung | Erwartung |
| --- | --- |
| `$?U3,123` ohne Tag mit CR | `>0E,11`. Der Wert bleibt unverändert. |
| `?U0,5` mit zwölf Prüfbytes, bisher Adresse 0 | `>5U0,5` mit zwölf Prüfbytes |
| `$?I3<CR>` und `$?T<CR>` bei Adresse 0 | `>0E,2<CR>` bzw. `>0T<CR>` |
| `$0I@` oder `$0I@@bad` mit CR | Stille |
| `$0I@AAAA` mit CR | `E,10` mit drei Prüfbytes |
| `$0I@bad$0I2` mit CR | Nur `>0I2,3,12` |
| `$1T`, `$01T`, fremde MAC oder einzelnes `$` während `0R9,12` | Knoten 0 setzt die Messreihe nach Busruhe fort |
| Neuer gültiger Befehl an dieselbe MAC während `R` | Keine weiteren alten Datenframes. Nur das neue Kommando bestimmt die Antwort. |
| `?S2`, vor Abschluss `0D0` mit ausreichendem Tag | Knoten 0 bricht ab, liefert den vorherigen Datensatz oder `E,20`. Andere Knoten messen weiter. |

Die automatisierten Prüfungen stehen in [test_od_term.c](../code/terminal/test_od_term.c) und [test_bus.py](../code/arduino/xiao_samd21_test/test_bus.py). Der Bustest mit `--settings` verändert und restauriert die Parameter eines einzelnen Testknotens. `--x-demo` setzt die unveränderte RAM-Demo voraus.
