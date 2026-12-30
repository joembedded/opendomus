# Der OpenDomus-Bus (OD-Bus) fürs Zuhause

**OpenDomus V0.2 · 30.12.2026** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

**OpenDomus soll sich mit einem einfachen Terminal bedienen lassen.** Wer einen Sensor anschließt oder einen Aktor ansteuert, soll die Anfrage und die Antwort direkt lesen und verstehen können. Beim XIAO-Testknoten bedeutet zum Beispiel `0X,3,63`, dass der simulierte Servo an Knoten 0 auf Kanal 3 einen Sollwert von 63 Prozent erhält.

Ebenso wichtig ist uns eine hohe Übertragungssicherheit. Ein verfälschter Messwert kann eine falsche Entscheidung auslösen, ein verfälschter Stellbefehl unmittelbar einen Aktor bewegen. Deshalb prüft der Knoten einen Stellbefehl, bevor er ihn ausführt. Die Prüfsummen schützen vor unbemerkten Übertragungsfehlern. Sie allein bieten keinen Schutz vor absichtlich gesendeten Befehlen.

## Einstieg in V0.2

| Ziel | Dokumente |
| --- | --- |
| Einen Knoten anschließen und testen | [Elektrische Schnittstelle](opendomus_hardware_spezifikation_physical_layer.md) · [XIAO und eigene Anwendungen](opendomus_arduino_sensoren_aktoren.md) · [Windows-Terminal](../code/terminal/od_term_de.md) |
| Geräte finden und einrichten | [Bus-Scan mit A](opendomus_busscan_arbitrierung.md) · [Identifikation mit I](opendomus_identifikation_kommando_i.md) · [Einstellungen mit U](opendomus_user_einstellungen_kommando_u.md) |
| Daten austauschen | [Messkommandos M, R, S und D](opendomus_mess_kommandos_mrsd.md) · [Aktoren mit X](opendomus_aktoren_kommando_x.md) |
| Einen eigenen Teilnehmer entwickeln | [Layer 2 mit Frameaufbau, Prüflängen, Fehlern und Zeiten](opendomus_protokollspezifikation_layer_2_framing_timing.md) |

Für V0.2 gelten die Dokumente in `docus`. Ältere Entwürfe in `ausgangsbasis` verwenden teilweise andere Kommandobuchstaben. In V0.2 steht `A` für den Bus-Scan und `S` für eine stille Messung.

## Warum noch ein Bus?

Am Heizkörper lassen sich Vorlauf, Rücklauf und Wandtemperatur mit drei dicht beieinanderliegenden Fühlern messen. Im Garten geht es vielleicht um die Bodenfeuchte, im Keller um einen Wasseralarm und in der Zisterne um den Füllstand. Für solche Aufgaben soll ein Sensornetz mit wenig Strom auskommen, leicht zu verdrahten sein und sich mit einem einfachen Terminal prüfen lassen.

Ein wichtiges Entwurfsziel ist ein Netz mit **100 Temperatursensoren an einem gemeinsamen Bus**. Drei Adern für Daten, Masse und Versorgung lassen sich als Linie, Stern, Baum oder Mischform verlegen. So kann man eine Messstelle am nächsten Abzweig ergänzen. Ein einziger Befehl `?S` startet die Messung an allen Sensoren. Auch mehrere Ventile können auf einen gemeinsamen [Aktorbefehl](opendomus_aktoren_kommando_x.md) reagieren, wenn ihre Anwendung diesen Broadcast unterstützt.

Für den Weg vom Master bis zum entferntesten Knoten streben wir **50–100 m Radius** an. Die [elektrische Auslegung für V0.2](opendomus_hardware_spezifikation_physical_layer.md) rechnet mit etwa 50–100 m Kabel insgesamt. Bei Verzweigungen zählen alle Äste mit. Das [Beispiel mit fünf Ästen](../Readme.md#wie-lassen-sich-100-sensoren-verdrahten) zeigt den Unterschied. Die Kombination aus 100 Knoten und maximalem Radius muss noch am realen Aufbau erprobt werden.

Funk spart Kabel, aber dicke Kellerwände und Erdreich erschweren die Übertragung. Auch der regelmäßige Batteriewechsel kann aufwendig sein. Bei Modbus über RS-485 muss man die Leitungsführung und den Abschluss des Busses einplanen. Für kleine Eigenbauprojekte können wiederum die Kosten für KNX-Geräte und Konfigurationssoftware den verfügbaren Rahmen übersteigen.

## Für welche Mikrocontroller ist der OD-Bus ausgelegt?

Wir legen OpenDomus für **Arduino-Projekte und stromsparende 32-Bit-Mikrocontroller** aus. Der XIAO SAMD21 mit Arduino ist unser Testknoten. Auch für eigene Anwendungen mit Zephyr sollen sich die kurzen, lesbaren Nachrichten mit wenig RAM verarbeiten lassen. Wer einen Sensor ergänzt, kann sich im [Arduino-Beispiel](opendomus_arduino_sensoren_aktoren.md) auf das Erfassen der Werte konzentrieren. Der Sketch übernimmt die Rahmung, die Prüfsumme und den Versand.

* **Schlafen und Aufwachen.** Wir gehen davon aus, dass ein Knoten zwischen Anfragen schlafen kann und nach wenigen Millisekunden wieder empfangsbereit ist. Weckbytes und eine gegebenenfalls anschließende Pause müssen diese Zeit überbrücken. Bei 9.600 Baud bleibt der Knoten nach der letzten Busaktivität noch mindestens 30 Zeichenzeiten (31,25 ms) wach. Die [Layer-2-Spezifikation](opendomus_protokollspezifikation_layer_2_framing_timing.md) zeigt, wie sich diese Zeiten aus der Baudrate berechnen lassen.
* **Prüfsummen.** Für kurze Frames planen wir pro BLAKE2s-Berechnung höchstens 1–2 ms ein. Damit bleibt bei 9.600 Baud auch nach dem Prüfen der Anfrage und dem Berechnen der Antwortprüfsumme reichlich Zeit bis zum spätesten Antwortbeginn nach rund 104 ms. Die tatsächliche Laufzeit ist auf der Zielhardware zu prüfen.
* **Gerätesuche und Arbitrierung.** Viele Mikrocontroller bringen ab Werk eine MAC-Adresse oder eine eindeutige Gerätekennung mit. Eine vorhandene EUI-64 kann direkt als 64-Bit-Kennung des OD-Busses dienen. Andernfalls braucht jeder Knoten eine dauerhaft zugeordnete, auf dem Bus eindeutige 64-Bit-Kennung. So kann der Master auch fabrikneue Geräte mit derselben Kurzadresse einzeln finden.

## Was wir von SDI-12 übernehmen

[SDI-12](https://www.sdi-12.org/) verbindet Datenlogger und Sensoren in der Umweltmesstechnik über drei Adern für Daten, Masse und Versorgung. Die Geräte tauschen lesbare Nachrichten aus und können zwischen den Messungen Strom sparen. Ein Zähler kann beispielsweise Impulse vor Ort erfassen und erst auf Anfrage die Summe übertragen. Das ist eine einfache Form von [Edge Computing](https://de.wikipedia.org/wiki/Edge_Computing).

Für den Einsatz im Haus greifen wir diese Idee auf und ändern einige Details der [SDI-12-Spezifikation](https://www.sdi-12.org/specification.php).

* **Serielle Schnittstelle.** SDI-12 verwendet 1.200 Baud, sieben Datenbits, gerade Parität und ein Stoppbit (7E1). Zum Wecken dient ein Break-Signal von mindestens 12 ms. Der OD-Bus nutzt standardmäßig 9.600 Baud und das verbreitete UART-Format 8N1.
* **Elektrische Anbindung.** Versorgung und Datenleitung sind getrennt. Auch bei einer Versorgung über 6,5 V liegt HIGH auf der Datenleitung üblicherweise bei 2,5–5 V. Unter 1 V liegt LOW. Dazwischen liegt ein Übergangsband mit einer empfohlenen Schaltschwelle um 1,7 V. Die [Hardware-Spezifikation](opendomus_hardware_spezifikation_physical_layer.md) beschreibt, wie sich diese Bänder projektspezifisch anpassen lassen und wie ein Master mit Operationsverstärker oder ein Knoten mit Transistoren die Leitung treiben kann.
* **Gerätesuche.** Haben zwei neue Sensoren dieselbe Werksadresse, lässt sich eine gemeinsame Antwort schwer zuordnen. Der OD-Bus kann die Geräte über ihre eindeutigen 64-Bit-Kennungen suchen.
* **Prüfsummen in beiden Richtungen.** Auch ein Schaltbefehl an eine Pumpe oder ein Ventil kann auf der Leitung verfälscht werden. Deshalb sieht der OD-Bus Prüfsummen für Anfragen und Antworten vor.

## Wie der OD-Bus funktioniert

Ein Master fragt einen Knoten über dessen Adresse ab. Bei der [Bus-Arbitrierung](opendomus_busscan_arbitrierung.md) fragt er mit `$?A,<lowMAC>,<highMAC><CR>` einen Bereich von Gerätekennungen ab. Alle passenden Knoten dürfen gleichzeitig die Datenleitung auf HIGH ziehen (Wired-OR). Der Master erkennt daran, ob mindestens ein Gerät im Bereich liegt. Durch Halbieren des Bereichs grenzt er die Kennung ein. Das Windows-Terminal prüft jeden belegten Bereich bis zur einzelnen Kennung. Der XIAO benötigt dafür keine Stummschaltung und unterstützt `Q` nicht.

Die [Layer-2-Spezifikation](opendomus_protokollspezifikation_layer_2_framing_timing.md) erlaubt Kurzadressen von `0` bis `255`. Fabrikneue Knoten haben die Kurzadresse `0`. Über den [User-Parameter `U0`](opendomus_user_einstellungen_kommando_u.md) vergibt der Master eine eindeutige Kurzadresse, üblicherweise von `1` bis `255`. Mit `?` spricht der Master alle Knoten an. Bei Befehlen mit Textantwort darf dabei nur ein Knoten antworten. Mit `$#0123456789abcdefI<CR>` fragt er einen einzelnen Knoten direkt über dessen MAC ab, auch wenn mehrere Geräte noch die Adresse `0` haben.

### Eine Antwort im Terminal lesen

Der Master beginnt jede Anfrage mit `$`, ein Knoten jede Antwortzeile mit `>` und seiner aktuellen Kurzadresse. So können die übrigen Knoten fremde Antworten verwerfen, ohne sie zu speichern oder ihre Prüfsumme zu berechnen. Die [Layer-2-Spezifikation](opendomus_protokollspezifikation_layer_2_framing_timing.md) beschreibt den Empfang, die Weckfolge und die Antwortzeiten.

```text
>1D0,21.4,42.1@Bzo1<CR>
```

Knoten `1` liefert mit `D0` zwei Messwerte aus dem [gemeinsamen Messwertpuffer](opendomus_mess_kommandos_mrsd.md). Für die Prüfsumme zählt der Text vom ersten `>` bis zur letzten `1` vor dem `@`. Das [BLAKE2s-Konsolenprogramm](../code/tests/blake2s_c_console_docu.md) berechnet für diese Eingabe bei drei Prüfbytes den Hexwert `073a35`. Auf der Leitung steht derselbe Wert als [Base64 ohne Padding](https://www.rfc-editor.org/rfc/rfc4648#section-4), hier `Bzo1`. Das abschließende `<CR>` steht für ein einzelnes Wagenrücklaufzeichen.

### Prüflänge auswählen und prüfen

Für **Messwerte empfehlen wir 3 Prüfbytes** (24 Bit, 4 Zeichen), für **Aktorbefehle 12 Prüfbytes** (96 Bit, 16 Zeichen). So nutzt jede Prüfsumme alle sechs Bits pro Base64-Zeichen. Ein Beispiel für einen [anwendungsspezifischen Aktorbefehl der Klasse 2](opendomus_aktoren_kommando_x.md) mit 12 Prüfbytes ist `$5X,FEED,123@SyL0WSf95WTWzW5W<CR>`.

Das Beispiel `X,FEED,123` setzt eine passende Anwendung voraus. Der XIAO simuliert stattdessen einen Servo auf Kanal 3. Die Tabelle zeigt die Dauer der Base64-Zeichen bei 9.600 Baud und 8N1. Für das einleitende `@` kommt jeweils eine Zeichenzeit von rund 1,04 ms hinzu.

| Prüfbytes | Prüfbits | Zeichen ohne Padding | Ungenutzte Bits im letzten Zeichen | Übertragungszeit |
| ---: | ---: | ---: | ---: | ---: |
| 2 | 16 | 3 | 2 | 3,13 ms |
| **3** | **24** | **4** | **0** | **4,17 ms** |
| 4 | 32 | 6 | 4 | 6,25 ms |
| 8 | 64 | 11 | 2 | 11,46 ms |
| **12** | **96** | **16** | **0** | **16,67 ms** |
| 16 | 128 | 22 | 4 | 22,92 ms |

**Was bringt ein einziges zusätzliches Zeichen?** Mit drei statt zwei Prüfbytes sinkt die Wahrscheinlichkeit eines unentdeckten zufälligen Übertragungsfehlers unter der Annahme gleichverteilter Prüfwerte von 1 zu 65.536 auf 1 zu 16.777.216. Das entspricht einer Verbesserung um den Faktor **256** – bei lediglich **1,04 ms zusätzlicher Übertragungszeit**. Gleichzeitig wird die Base64-Kodierung vollständig ausgenutzt.

Bei den empfohlenen 12 Prüfbytes für Aktorbefehle liegt diese Wahrscheinlichkeit unter derselben Annahme bei 2⁻⁹⁶. Mit 16 Prüfbytes sinkt sie auf 2⁻¹²⁸. Dass ein zufälliger Bitfehler unentdeckt bleibt, ist damit äußerst unwahrscheinlich.

Auch [SDI-12, Abschnitt 4.4.12.2](https://www.sdi-12.org/current_specification/SDI-12%20Specification%201.4%20February%2020%202023.pdf#page=28) überträgt seine 16-Bit-CRC in drei ASCII-Zeichen. Der Faktor 256 vergleicht zwei BLAKE2s-Längen. Die Fehlererkennung einer CRC hängt vom konkreten Fehlermuster ab.

Auf dem OD-Bus lässt sich die Länge der [BLAKE2s-Prüfsumme](https://www.rfc-editor.org/rfc/rfc7693) zwischen 2 und 16 Byte wählen. Der Empfänger prüft die für das Kommando festgelegte Mindestlänge. Bei erlaubten Anfragen ohne Prüfsumme entfällt auch das `@`. So kann ein einzelner Sensor auf `$?I<CR>` mit `>3I0,Test-Sensor-ODB,V0.1<CR>` antworten. Nur wenn die Anfrage eine Prüfsumme enthält, trägt die Antwort ebenfalls eine eigene Prüfsumme.

**Ohne geheimen Schlüssel** hilft die Prüfsumme, Übertragungsfehler zu erkennen. Sie bestätigt weder die Identität des Absenders noch verhindert sie das erneute Senden eines aufgezeichneten Befehls.

## Ausblick auf höhere Baudraten und Binärblöcke

**Der OD-Bus startet regulär mit 9.600 Baud und 8N1.** Gerade bei langen Leitungen hängt die Signalqualität stark vom Aufbau ab. Deshalb beschreiben wir die [Bustreiber und ihre Reichweite](opendomus_hardware_spezifikation_physical_layer.md) bewusst vorsichtig. Entscheidend ist, ob der Pegel am jeweiligen Empfänger rechtzeitig und zuverlässig erkannt wird.

Für spätere Versionen planen wir zwei Erweiterungen.

* **Baudrate umschalten.** Ein eigenes Kommando soll den Wechsel auf eine höhere Baudrate ermöglichen, zum Beispiel auf 38.400 Baud, wenn die Leitung und alle beteiligten Geräte dafür geeignet sind.
* **Binärblöcke übertragen.** Größere Datenmengen sollen sich in einem optionalen Binärblockmodus schnell und mit möglichst wenig Energie übertragen lassen. Ein Ziel ist, die Zeit zu verkürzen, in der Sender und Empfänger wach bleiben müssen.

Beide Erweiterungen werden erst nach V0.2 spezifiziert. Für alltägliche Messungen, Stellbefehle und die Fehlersuche bleiben menschenlesbare Kommandos der Ausgangspunkt.

## Mitmachen

Wir freuen uns über eine breite Community, vom ersten Arduino-Projekt bis zur eigenen Platine. Zeigt uns, welche Sensoren und Aktoren ihr angeschlossen habt, teilt eure Schaltungen und euren Code oder sagt uns, wo die Anleitung beim ersten Versuch noch Fragen offenlässt.

Besonders hilfreich sind Erfahrungen mit langen Leitungen. Mit Angaben zu Kabeltyp, Gesamtlänge, Teilnehmerzahl, Pull-down und Baudrate können andere euren Aufbau nachvollziehen. Auch ein Versuch, bei dem die Übertragung erst bei einer niedrigeren Baudrate zuverlässig lief, hilft bei der Auslegung der Treiber.

Die Ausgangsspezifikation steht unter der [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE).
