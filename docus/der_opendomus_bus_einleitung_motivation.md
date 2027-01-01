# Der OpenDomus-Bus (OD-Bus) fürs Zuhause

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

**OpenDomus soll sich mit einem einfachen Terminal bedienen lassen.** Wer einen Sensor anschließt oder einen Aktor ansteuert, soll die Anfrage und die Antwort direkt lesen und verstehen können. Beim XIAO-Testknoten bedeutet zum Beispiel `0X,3,63`, dass der simulierte Servo an Knoten 0 auf Kanal 3 einen Sollwert von 63 Prozent erhält.

**Jeder Knoten verwaltet seinen Energiehaushalt selbst.** Ein Temperatursensor kann jede Sekunde kurz aufwachen, messen und seine Statistik aktualisieren. Dazwischen schläft er. Der Master fragt einmal pro Minute die fertige Auswertung ab. Wie oft der Sensor misst und wie oft Daten über das Kabel gehen, lässt sich so unabhängig voneinander wählen.

Für die Übertragung kann der Master eine Prüfsumme mitsenden. Der Knoten prüft jedes vorhandene Prüffeld und entscheidet nach den Regeln des jeweiligen Befehls, ob die Länge ausreicht. Bei gefährlichen Aktionen muss die Anwendung zusätzliche Freigaben vorsehen.

## Einstieg in V0.3

| Ziel | Dokumente |
| --- | --- |
| Einen Knoten anschließen und testen | [Elektrische Schnittstelle](opendomus_hardware_spezifikation_physical_layer.md) · [XIAO und eigene Anwendungen](opendomus_arduino_sensoren_aktoren.md) · [Windows-Terminal](../code/terminal/od_term_de.md) |
| Geräte finden und einrichten | [Bus-Scan mit A](opendomus_busscan_arbitrierung.md) · [Identifikation mit I](opendomus_identifikation_kommando_i.md) · [Einstellungen mit U](opendomus_user_einstellungen_kommando_u.md) |
| Daten austauschen | [Messkommandos M, R, S und D sowie Stopp mit T](opendomus_mess_kommandos_mrsd.md) · [Aktoren mit X](opendomus_aktoren_kommando_x.md) |
| Einen eigenen Teilnehmer entwickeln | [Layer 2 mit Frameaufbau, Prüflängen, Fehlern und Zeiten](opendomus_protokollspezifikation_layer_2_framing_timing.md) |

Verbindlich ist der [Protokollvertrag V0.3](protocol_contract.md). Ältere Entwürfe in `ausgangsbasis` verwenden teilweise andere Kommandobuchstaben. In V0.3 steht `A` für den Bus-Scan und `S` für eine stille Messung.

## Warum noch ein Bus?

Am Heizkörper lassen sich Vorlauf, Rücklauf und Wandtemperatur mit drei dicht beieinanderliegenden Fühlern messen. Im Garten geht es vielleicht um die Bodenfeuchte, im Keller um einen Wasseralarm und in der Zisterne um den Füllstand. Für solche Aufgaben soll ein Sensornetz mit wenig Strom auskommen, leicht zu verdrahten sein und sich mit einem einfachen Terminal prüfen lassen.

Ein wichtiges Entwurfsziel ist ein Netz mit **100 Temperatursensoren an einem gemeinsamen Bus**. Datenader und Masse lassen sich als Linie, Stern, Baum oder Mischform verlegen. Eine dritte Ader kann die Knoten versorgen. So kann man eine Messstelle am nächsten Abzweig ergänzen. Ein einziger Befehl `?S` startet die Messung an allen Sensoren. Auch mehrere Ventile können auf einen gemeinsamen [Aktorbefehl](opendomus_aktoren_kommando_x.md) reagieren, wenn ihre Anwendung diesen Broadcast unterstützt.

Für den Weg vom Master bis zum entferntesten Knoten streben wir **50–100 m Radius** an. Die [elektrische Auslegung für V0.3](opendomus_hardware_spezifikation_physical_layer.md) rechnet mit etwa 50–100 m Kabel insgesamt. Bei Verzweigungen zählen alle Äste mit. Das [Beispiel mit fünf Ästen](../Readme.md#wie-lassen-sich-100-sensoren-verdrahten) zeigt den Unterschied. Die Kombination aus 100 Knoten und maximalem Radius muss noch am realen Aufbau erprobt werden.

Funk spart Kabel, aber dicke Kellerwände und Erdreich erschweren die Übertragung. Auch der regelmäßige Batteriewechsel kann aufwendig sein. Bei Modbus über RS-485 muss man die Leitungsführung und den Abschluss des Busses einplanen. Für kleine Eigenbauprojekte können wiederum die Kosten für KNX-Geräte und Konfigurationssoftware den verfügbaren Rahmen übersteigen.

## Schlafen, messen und vor Ort rechnen

Die Idee für die Energieverwaltung stammt von [SDI-12](https://www.sdi-12.org/current_specification/SDI-12%20Specification%201.4%20February%2020%202023.pdf#page=42). Dort gehört der stromsparende Bereitschaftszustand zum Protokoll. Ein Break weckt die Sensoren. Beim OD-Bus übernehmen Nullbytes vor dem `$` diese Aufgabe. Der Master lässt den Knoten Zeit, ihren UART wieder einzuschalten. Der einzelne Knoten entscheidet, welche Schaltungsteile er in der Zwischenzeit braucht.

Für diese Entscheidung sind drei Fragen wichtig.

* **Was muss weiterlaufen?** Ein Wasserzähler muss jeden Impuls erfassen. Je nach Hardware kann ein Zähler weiterarbeiten, während die CPU schläft. Der [Impulszähler im XIAO-Beispiel](opendomus_arduino_sensoren_aktoren.md#impulse-auf-d2-zählen) hält die CPU dafür wach.
* **Was weckt den Knoten?** Neben der Busleitung kann ein lokaler Zeitgeber die nächste Messung auslösen. Auch Verkehr für einen anderen Teilnehmer kann den Knoten wecken. Erst nach dem Empfang der Adresse weiß er, ob die Anfrage ihn betrifft.
* **Wann darf der Knoten schlafen?** Bei Busruhe ohne offenen Auftrag kann er nach der [Inaktivitätsfrist](protocol_contract.md#zeitgrenzen) schlafen. Während `M`, `R` und auch `S` bleibt er empfangsbereit. So kann der Master den Auftrag im vorgesehenen Zeitfenster ablösen.

### Beispiel für Edge Computing am Heizungsrohr

Ein Knoten misst einmal pro Sekunde die Vorlauftemperatur. Bei jedem Messwert aktualisiert er Minimum, Maximum, Summe und Anzahl der gültigen Werte. Am Minutenende berechnet er den Mittelwert und legt die fertige Statistik getrennt von der laufenden Minute ab. Dafür braucht er keine Liste aller Einzelwerte.

Ein eigenes [Messprogramm](opendomus_mess_kommandos_mrsd.md#6-beispiel-einer-lokalen-statistik) liefert auf Anfrage vier Felder. Bei 60 gültigen Messungen erhält der Master mit einem einzigen Abruf den niedrigsten, mittleren und höchsten Wert sowie die Anzahl. Die Extremwerte machen auch kurze Temperaturspitzen sichtbar. Die zeitliche Reihenfolge der Einzelwerte geht bei dieser Verdichtung verloren. Wer den Verlauf braucht, kann ihn zusätzlich im Knoten speichern.

Die lokale Auswertung spart Übertragungen und damit auch Weckvorgänge bei den übrigen Teilnehmern. Ob der Knoten insgesamt weniger Energie benötigt, hängt vom Aufwand für Messung, Berechnung, Aufwachen und Übertragung ab. Der Master bestimmt weiterhin, wann der Knoten senden darf.

### Wie unterscheiden sich die Weckverfahren?

Bei [Modbus RTU](https://www.modbus.org/file/secure/modbusoverserial.pdf#page=13) trennt eine Sendepause die Frames. Danach folgt bereits die Adresse. Ein Gerät mit abgeschaltetem UART muss daher selbst sicherstellen, dass es das erste Byte erfasst. Eine eigene Weckfolge vor der Adresse sieht das RTU-Format nicht vor. Auch andere Busse kennen Energiesparverfahren, etwa [CAN mit optionalem selektivem Aufwecken](https://www.can-cia.org/can-knowledge/physical-layer-options). Beim OD-Bus sendet der Master zum Wecken Nullbytes über seinen UART. Der Knoten braucht dafür eine geeignete Weckquelle an der Empfangsleitung.

## Für welche Mikrocontroller ist der OD-Bus ausgelegt?

**ODB ist plattformunabhängig.** Der XIAO SAMD21 mit Arduino dient als einfache Referenzimplementierung. Für weitere Knoten ist beispielsweise der nRF54L15 mit Zephyr vorgesehen. Wer einen Sensor ergänzt, kann sich im [Arduino-Beispiel](opendomus_arduino_sensoren_aktoren.md) auf das Erfassen der Werte konzentrieren. Der Sketch übernimmt die Rahmung, die Prüfsumme und den Versand.

* **Aufwachzeit.** Die Weckfolge muss auch für den langsamsten angesprochenen Knoten reichen. Das [Windows-Terminal](../code/terminal/od_term_de.md) lässt dem XIAO bei regulären Anfragen rund 13,1 ms von der ersten Weckflanke bis zum Startbit von `$`.
* **Prüfsummen.** Für kurze Frames planen wir pro BLAKE2s-Berechnung höchstens 1–2 ms ein. Damit bleibt bei 9.600 Baud auch nach dem Prüfen der Anfrage und dem Berechnen der Antwortprüfsumme reichlich Zeit bis zum spätesten Antwortbeginn nach rund 104 ms. Die tatsächliche Laufzeit ist auf der Zielhardware zu prüfen.
* **Gerätesuche und Arbitrierung.** Viele Mikrocontroller bringen ab Werk eine MAC-Adresse oder eine eindeutige Gerätekennung mit. Eine vorhandene EUI-64 kann direkt als 64-Bit-Kennung des OD-Busses dienen. Andernfalls braucht jeder Knoten eine dauerhaft zugeordnete, auf dem Bus eindeutige 64-Bit-Kennung. So kann der Master auch fabrikneue Geräte mit derselben Kurzadresse einzeln finden.

## Was wir von SDI-12 übernehmen

[SDI-12](https://www.sdi-12.org/) verbindet Datenlogger und Sensoren in der Umweltmesstechnik über drei Adern für Daten, Masse und Versorgung. Wir übernehmen die Idee, lesbare Nachrichten mit einer festgelegten Weckprozedur für schlafende Sensoren zu verbinden.

Im Vergleich zur [SDI-12-Spezifikation](https://www.sdi-12.org/specification.php) unterscheiden sich unter anderem die folgenden Punkte.

* **Serielle Schnittstelle.** SDI-12 verwendet 1.200 Baud, sieben Datenbits, gerade Parität und ein Stoppbit (7E1). Zum Wecken dient ein Break-Signal von mindestens 12 ms. Der OD-Bus nutzt standardmäßig 9.600 Baud und das verbreitete UART-Format 8N1.
* **Elektrische Anbindung.** Versorgung und Datenleitung sind getrennt. Auch bei einer Versorgung über 6,5 V liegt HIGH auf der Datenleitung üblicherweise bei 2,5–5 V. Unter 1 V liegt LOW. Dazwischen liegt ein Übergangsband mit einer empfohlenen Schaltschwelle um 1,7 V. Die [Hardware-Spezifikation](opendomus_hardware_spezifikation_physical_layer.md) beschreibt, wie sich diese Bänder projektspezifisch anpassen lassen und wie ein Master mit Operationsverstärker oder ein Knoten mit Transistoren die Leitung treiben kann.
* **Gerätesuche.** Haben zwei neue Sensoren dieselbe Werksadresse, lässt sich eine gemeinsame Antwort schwer zuordnen. Der OD-Bus kann die Geräte über ihre eindeutigen 64-Bit-Kennungen suchen.
* **Prüfsummen in beiden Richtungen.** Auch ein Schaltbefehl an eine Pumpe oder ein Ventil kann auf der Leitung verfälscht werden. Deshalb sieht der OD-Bus Prüfsummen für Anfragen und Antworten vor.

## Wie der OD-Bus funktioniert

Ein Master fragt einen Knoten über dessen Adresse ab. Bei der [Bus-Arbitrierung](opendomus_busscan_arbitrierung.md) fragt er mit `$?A,<lowMAC>,<highMAC><CR>` einen Bereich von Gerätekennungen ab. Alle passenden Knoten dürfen gleichzeitig die Datenleitung auf HIGH ziehen (Wired-OR). Der Master erkennt daran, ob mindestens ein Gerät im Bereich liegt. Durch Halbieren des Bereichs grenzt er die Kennung ein. Das Windows-Terminal prüft jeden belegten Bereich bis zur einzelnen Kennung. Der XIAO benötigt dafür keine Stummschaltung und unterstützt `Q` nicht.

Der [Protokollvertrag](protocol_contract.md#2-frames-und-adressen) erlaubt Kurzadressen von `0` bis `255`. Fabrikneue Knoten haben die Kurzadresse `0`. Über den [User-Parameter `U0`](opendomus_user_einstellungen_kommando_u.md) vergibt der Master eine eindeutige Kurzadresse, üblicherweise von `1` bis `255`. Mit `?` spricht der Master alle Knoten an. Bei Befehlen mit Textantwort darf dabei nur ein Knoten antworten. Mit `$#0123456789abcdefI<CR>` fragt er einen einzelnen Knoten direkt über dessen MAC ab, auch wenn mehrere Geräte noch die Adresse `0` haben.

### Eine Antwort im Terminal lesen

Der Master beginnt jede Anfrage mit `$`, ein Knoten jede Antwortzeile mit `>` und seiner aktuellen Kurzadresse. So können die übrigen Knoten fremde Antworten verwerfen, ohne sie zu speichern oder ihre Prüfsumme zu berechnen. Die [Layer-2-Spezifikation](opendomus_protokollspezifikation_layer_2_framing_timing.md) beschreibt den Empfang, die Weckfolge und die Antwortzeiten.

```text
>1D0,21.4,42.1@Bzo1<CR>
```

Knoten `1` liefert mit `D0` zwei Messwerte aus dem [gemeinsamen Messwertpuffer](opendomus_mess_kommandos_mrsd.md). Für die Prüfsumme zählt der Text vom ersten `>` bis zur letzten `1` vor dem `@`. Das [BLAKE2s-Konsolenprogramm](../code/tests/blake2s_c_console_docu.md) berechnet für diese Eingabe bei drei Prüfbytes den Hexwert `073a35`. Auf der Leitung steht derselbe Wert als [Base64 ohne Padding](https://www.rfc-editor.org/rfc/rfc4648#section-4), hier `Bzo1`. Das abschließende `<CR>` steht für ein einzelnes Wagenrücklaufzeichen.

### Prüflänge auswählen und prüfen

Für **Messwerte empfehlen wir 3 Prüfbytes** (24 Bit, 4 Zeichen), für **kritische Stellbefehle 12 Prüfbytes** (96 Bit, 16 Zeichen). So nutzt jede Prüfsumme alle sechs Bits pro Base64-Zeichen. Ein Beispiel für einen [anwendungsspezifischen Aktorbefehl](opendomus_aktoren_kommando_x.md) mit 12 Prüfbytes ist `$5X,FEED,123@SyL0WSf95WTWzW5W<CR>`.

Das Beispiel `X,FEED,123` setzt eine passende Anwendung voraus. Der XIAO simuliert eine LED sowie zwei Servos. Die Anwendung wählt die erforderliche Prüflänge pro Funktion. Die Tabelle zeigt die Dauer der Base64-Zeichen bei 9.600 Baud und 8N1. Für das einleitende `@` kommt jeweils eine Zeichenzeit von rund 1,04 ms hinzu.

| Prüfbytes | Prüfbits | Zeichen ohne Padding | Ungenutzte Bits im letzten Zeichen | Übertragungszeit |
| ---: | ---: | ---: | ---: | ---: |
| 2 | 16 | 3 | 2 | 3,13 ms |
| **3** | **24** | **4** | **0** | **4,17 ms** |
| 4 | 32 | 6 | 4 | 6,25 ms |
| 8 | 64 | 11 | 2 | 11,46 ms |
| **12** | **96** | **16** | **0** | **16,67 ms** |
| 16 | 128 | 22 | 4 | 22,92 ms |

**Was bringt ein einziges zusätzliches Zeichen?** Mit drei statt zwei Prüfbytes sinkt die Wahrscheinlichkeit eines unentdeckten zufälligen Übertragungsfehlers unter der Annahme gleichverteilter Prüfwerte von 1 zu 65.536 auf 1 zu 16.777.216. Das entspricht einer Verbesserung um den Faktor **256** – bei lediglich **1,04 ms zusätzlicher Übertragungszeit**. Gleichzeitig wird die Base64-Kodierung vollständig ausgenutzt.

Bei 12 Prüfbytes liegt diese Wahrscheinlichkeit unter derselben Annahme bei 2⁻⁹⁶. Mit 16 Prüfbytes sinkt sie auf 2⁻¹²⁸. Dass ein zufälliger Bitfehler unentdeckt bleibt, ist damit äußerst unwahrscheinlich.

Auch [SDI-12, Abschnitt 4.4.12.2](https://www.sdi-12.org/current_specification/SDI-12%20Specification%201.4%20February%2020%202023.pdf#page=28) überträgt seine 16-Bit-CRC in drei ASCII-Zeichen. Der Faktor 256 vergleicht zwei BLAKE2s-Längen. Die Fehlererkennung einer CRC hängt vom konkreten Fehlermuster ab.

Auf dem OD-Bus lässt sich die Länge der [BLAKE2s-Prüfsumme](https://www.rfc-editor.org/rfc/rfc7693) zwischen 2 und 16 Byte wählen. Der Empfänger prüft die für das Kommando festgelegte Mindestlänge. Bei erlaubten Anfragen ohne Prüfsumme entfällt auch das `@`. So kann ein einzelner Sensor auf `$?I<CR>` mit `>3I0,Test-Sensor-ODB,V0.1<CR>` antworten. Nur wenn die Anfrage eine Prüfsumme enthält, trägt die Antwort ebenfalls eine eigene Prüfsumme.

**Ohne geheimen Schlüssel** hilft die Prüfsumme, Übertragungsfehler zu erkennen. Sie bestätigt weder die Identität des Absenders noch verhindert sie das erneute Senden eines aufgezeichneten Befehls.

## Ausblick auf höhere Baudraten und Binärblöcke

**Der OD-Bus startet regulär mit 9.600 Baud und 8N1.** Gerade bei langen Leitungen hängt die Signalqualität stark vom Aufbau ab. Deshalb beschreiben wir die [Bustreiber und ihre Reichweite](opendomus_hardware_spezifikation_physical_layer.md) bewusst vorsichtig. Entscheidend ist, ob der Pegel am jeweiligen Empfänger rechtzeitig und zuverlässig erkannt wird.

Für spätere Versionen planen wir zwei Erweiterungen.

* **Baudrate umschalten.** Ein eigenes Kommando soll den Wechsel auf eine höhere Baudrate ermöglichen, zum Beispiel auf 38.400 Baud, wenn die Leitung und alle beteiligten Geräte dafür geeignet sind.
* **Binärblöcke übertragen.** Größere Datenmengen sollen sich in einem optionalen Binärblockmodus schnell und mit möglichst wenig Energie übertragen lassen. Ein Ziel ist, die Zeit zu verkürzen, in der Sender und Empfänger wach bleiben müssen.

Beide Erweiterungen werden erst nach V0.3 spezifiziert. Für alltägliche Messungen, Stellbefehle und die Fehlersuche bleiben menschenlesbare Kommandos der Ausgangspunkt.

## Mitmachen

Wir freuen uns über eine breite Community, vom ersten Arduino-Projekt bis zur eigenen Platine. Zeigt uns, welche Sensoren und Aktoren ihr angeschlossen habt, teilt eure Schaltungen und euren Code oder sagt uns, wo die Anleitung beim ersten Versuch noch Fragen offenlässt.

Besonders hilfreich sind Erfahrungen mit langen Leitungen. Mit Angaben zu Kabeltyp, Gesamtlänge, Teilnehmerzahl, Pull-down und Baudrate können andere euren Aufbau nachvollziehen. Auch ein Versuch, bei dem die Übertragung erst bei einer niedrigeren Baudrate zuverlässig lief, hilft bei der Auslegung der Treiber.

Die Ausgangsspezifikation steht unter der [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE).
