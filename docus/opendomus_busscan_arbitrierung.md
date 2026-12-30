# OpenDomus (OD-Bus) – Bus-Arbitrierung (Bus-Scan)

**OpenDomus V0.2 · 30.12.2026** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Layer 2](opendomus_protokollspezifikation_layer_2_framing_timing.md) · [Elektrische Schnittstelle](opendomus_hardware_spezifikation_physical_layer.md) · [Windows-Terminal](../code/terminal/od_term_de.md#busscan)

## 1. Zweck und Prinzip

Das Broadcast-Kommando `A` findet Teilnehmer auch dann, wenn mehrere fabrikneue Knoten die Kurzadresse `0` haben. Der Master fragt einen Bereich von 64-Bit-Kennungen ab. Alle passenden Knoten dürfen gleichzeitig einen HIGH-Puls auf ODB erzeugen (Wired-OR). Ein Puls bedeutet, dass mindestens ein Knoten im Bereich liegt. Wie viele Knoten geantwortet haben, lässt sich daraus nicht ableiten.

Jeder Knoten braucht eine dauerhaft zugeordnete, auf dem Bus eindeutige [OD-MAC](opendomus_identifikation_kommando_i.md). Zwei Geräte mit derselben OD-MAC kann der Scan nicht unterscheiden.

## 2. Kommando-Syntax (`A`)

```text
$?A,<lowMAC>,<highMAC>[@<Tag>]<CR>
```

Beide Grenzen gehören zum Suchbereich. Jede Grenze besteht aus genau 16 Hexziffern (`0–9`, `a–f`) einschließlich führender Nullen, ohne `#`. Die untere Grenze darf die obere nicht überschreiten. Bei einer einzelnen Kennung sind beide gleich.

`A` gehört zur Sicherheitsklasse 0. Ein Tag ist optional. Wenn vorhanden, muss er korrekt sein und 2 bis 16 Prüfbytes umfassen. Fehlerhafte Broadcasts bleiben stumm. Der Antwortpuls selbst enthält nie einen Tag. Der XIAO unterstützt `A` nur als Broadcast. Eine gültige Einzelanfrage mit `A` erhält `E,1`.

Beide Beispiele fragen den gesamten Adressraum ab. Das zweite verwendet drei Prüfbytes.

```text
$?A,0000000000000000,ffffffffffffffff<CR>
$?A,0000000000000000,ffffffffffffffff@l9gv<CR>
```

## 3. Antwortverhalten und Signalpegel

Nach dem Stoppbit des Anfrage-CR prüft jeder Knoten, ob `lowMAC ≤ eigene MAC ≤ highMAC` gilt. Bei einem Treffer zieht er den TX-Ausgang des UART auf LOW. Die invertierende Sendestufe treibt ODB auf HIGH. Am RX-Eingang des Masters entsteht dadurch ein UART-Break. Alle anderen Knoten geben die Leitung frei. Überlappende Pulse erscheinen als gemeinsames Signal.

Die folgenden Zeiten gelten für **9.600 Baud und 8N1**. Die allgemeine Untergrenze von 3 Zeichenzeiten entspricht 3,125 ms. Für `A` gilt die längere Mindestwartezeit von 5 ms. Ein Treffer erzeugt einen 30 ms langen Puls. Der XIAO beginnt nach etwa 5,5 ms.

```text
Zeit ab Anfrage-CR        0 ms       5,5 ms                35,5 ms
ODB am XIAO               LOW _______|‾‾‾‾‾‾‾ HIGH ‾‾‾‾‾‾‾|______ LOW
RX am Master              HIGH ‾‾‾‾‾‾|_______ LOW ________|‾‾‾‾‾‾ HIGH
```

Der Puls muss spätestens nach 100 Zeichenzeiten enden (104,17 ms bei 9.600 Baud). Der Master muss das für alle angeschlossenen Knoten vereinbarte Pulsfenster abdecken. Die festen Zeiten des XIAO gelten nur für 9.600 Baud. Bei 38.400 Baud dauern 100 Zeichenzeiten nur 26,04 ms. Dafür ist in V0.2 kein gemeinsames Scan-Timing festgelegt.

### Auswertung am Master

Der Master trennt das Echo der eigenen Anfrage vom Antwortpuls. Bei einem UART können ein Break, ein Framing-Fehler oder ein empfangenes Nullbyte auf einen Treffer hinweisen. Bleibt die Leitung während des gesamten Fensters in Ruhe, entfällt der Suchzweig. Bei Störungen oder zweifelhaften Treffern den Bereich erneut prüfen.

Das Windows-Terminal prüft das Echo einschließlich der Weckbytes und wartet **65 ms ab erkanntem Echoende**. In dieser Zeit wertet es jedes weitere Byte, einen Break oder einen Framing-Fehler als Treffer. Das Fenster enthält Reserve für den XIAO. Für Knoten, die das allgemeine 100-T-Fenster ausschöpfen, ist es zu kurz. Ein fehlerhaftes oder unvollständiges Echo bricht den Scan ab.

## 4. Ablauf der Binärsuche

1. Der Master fragt zunächst den gesamten Bereich von `0000000000000000` bis `ffffffffffffffff` ab.
2. Bleibt der Bereich stumm, kehrt die Suche zum nächsten offenen Bereich zurück.
3. Bei einem Treffer mit gleichen Grenzen ist die Kennung gefunden. Der Master speichert sie genau einmal.
4. Bei einem Treffer mit verschiedenen Grenzen berechnet er `mid = low + (high - low) / 2` mit ganzzahliger Division. Er prüft erst `[low, mid]`, dann `[mid + 1, high]` jeweils nach denselben Regeln. Die Bereiche überlappen sich nicht. Eine Stummschaltung mit `Q` ist überflüssig.

Im Terminal startet **Tab** den Vollscan. **F2** zeigt die Liste der gefundenen Kennungen. Weitere Schritte führt der Benutzer selbst aus. Zum Beispiel fragt `#0123456789abcdefI1` die Kennung und Protokollversion ab. Mit `#0123456789abcdefU0,5` lässt sich anschließend die freie Kurzadresse 5 vergeben. Für diesen [Schreibzugriff](opendomus_user_einstellungen_kommando_u.md) das Terminal ab Werk mit zwölf Prüfbytes starten. Die Bestätigung beginnt mit `>5U0,5`.

## 5. Timing und Scan-Dauer im Windows-Terminal

Ein leerer Bus benötigt eine Abfrage. Bei einem einzigen Knoten sind es **129 Abfragen**. Auf die erste Abfrage folgen 64 Teilungen mit jeweils zwei geprüften Hälften. Bei mehreren Knoten hängt die Anzahl davon ab, wie viele gemeinsame Anfangsbits ihre Kennungen haben.

Bei 9.600 Baud und 8N1 dauert jedes Byte rund 1,0417 ms. Pro Schritt sendet das Terminal drei Nullbytes (3,125 ms), wartet etwa 10 ms, sendet den Frame einschließlich CR und wartet nach dem Echo 65 ms. Das gilt bei Treffern und bei Stille. Der Puls liegt innerhalb der Wartezeit.

| Prüfbytes | Frame ab `$` einschließlich CR | Zeit pro Abfrage | Vollscan mit einem Knoten |
| ---: | ---: | ---: | ---: |
| 0 | 38 Byte | 117,7 ms | 15,2 s |
| 3 | 43 Byte | 122,9 ms | 15,9 s |
| 12 | 55 Byte | 135,4 ms | 17,5 s |

Die Tabelle zeigt Rechenwerte. USB-Übertragung, Echolatenz und Betriebssystem können den Scan verlängern.
