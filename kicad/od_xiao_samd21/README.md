# OpenDomus ODB · XIAO SAMD21 · Rev. 1.4

In KiCad 10 die Datei **od_xiao_samd21.kicad_pro** öffnen. Schaltplan und Platine sind über die Symbol-IDs verknüpft. Nach Schaltplanänderungen die Leiterplatte mit F8 aktualisieren und die Kupferflächen mit B neu füllen. Die 3D-Ansicht im Leiterplatteneditor öffnet sich mit Alt+3.

## Steckbrett und Montage

J2 und J3 liegen direkt neben den Randpads des Moduls. Zuerst U1 flach auf die Unterseite löten, anschließend die zwei 7-poligen Stiftleisten von unten einsetzen und von oben verlöten. Die langen Enden zeigen zum Steckbrett. Beide Leisten beim Löten parallel halten.

| Blick von oben, USB-C links | links | | | | | | rechts |
| --- | --- | --- | --- | --- | --- | --- | --- |
| J2 oben, Pin 1 links | D0 | D1 | D2 | D3 | D4 | D5 | TX (D6) |
| J3 unten, Pin 1 rechts | XIAO_5V | GND | 3V3 | D10 | D9 | D8 | RX (D7) |

J2.1–J2.7 entsprechen U1.1–U1.7. J3.1–J3.7 entsprechen U1.8–U1.14. TX und RX sind zugleich mit dem Businterface verbunden. Der mit 5V beschriftete Anschluss J3.7 liegt am XIAO hinter D3.

- 2,54 mm Raster und 22,86 mm Reihenabstand (9 Raster). Bei einem üblichen Steckbrett mit den Reihen A–J und 7,62 mm Mittelabstand in B und I einsetzen. A und J bleiben für Drahtbrücken frei.
- **Erhöhte Stiftleisten** vorsehen, z. B. [Samtec DW-07-08-T-S-200](https://www.digikey.com/en/products/detail/samtec-inc/DW-07-08-T-S-200/6730431). Der Abstand zwischen Platine und Steckbrett beträgt dann nominell 5,08 mm, die freien Steckstifte sind 5,59 mm lang. Das XIAO-Modell ragt rund 4,55 mm unter die Platine. Bei 2,54 mm hohem Kunststoffkörper würde das Modul zuerst aufsetzen.
- Die verbleibenden ca. 0,5 mm sind ein Nennmaß. Reale Lötspalte, USB-Stecker, Abstandshalter und das konkrete Steckbrett vor der Serie prüfen. Die Lötenden von J1 kurz halten.
- Für J2/J3 sind der KiCad-Standardfootprint PinHeader_1x07_P2.54mm_Vertical und ein lokal erstelltes, vereinfachtes Höhenmodell hinterlegt. Bei einem Austausch des Footprints die STEP-Zuordnung zu `lib/3d/DW-07-08-T-S-200.step` beibehalten.

## Anschließen und testen

Bei Blick auf die Oberseite liegt die USB-C-Buchse links und die Klemme rechts. **Die Reihenfolge der Anschlüsse am rechten Rand ist gegenüber dem ursprünglichen Gemini-Layout umgedreht.** Die Nummern und Netze sind gleich geblieben. Die Öffnungen der gewählten Phoenix-Klemme zeigen nach außen.

| J1 | Lage von oben gesehen | Netz |
| --- | --- | --- |
| 3 | oben | GND |
| 2 | Mitte | ODB |
| 1 | unten, Dreieck | VIN auf dem Bestückungsdruck, VSUP im Schaltplan |

- **U2 bestückt, JP1 offen** ist die Standardvariante. V5_REG liegt am Ausgang des MCP1703AT-5002E/CB. D3 führt von V5_REG zu XIAO_5V. Q1.2 (Emitter), R3.1, J3.7 und U1.14 liegen gemeinsam an der Kathode von D3. C4 (100 nF, 0603, X7R, 50 V) liegt direkt zwischen dem Emitter von Q1 und GND. Bei externer Versorgung ist die Treiberspannung um die lastabhängige Durchlassspannung von D3 niedriger als der Reglerausgang.
- **Betrieb nur über USB** erfolgt mit offenem VIN an J1.1. Das Modul speist XIAO_5V über seine eigene Diode D4, siehe [Seeed-Schaltplan](https://files.seeedstudio.com/wiki/Seeeduino-XIAO/res/Seeeduino-XIAO-v1.0-SCH-191112.pdf). D3 sperrt in Richtung U2. Die Versorgung des Treibers an J3.7 gegen J3.6 messen. TP1 (REG) zeigt den Reglerausgang vor D3 und ist dafür bei USB-Betrieb ungeeignet.
- **JP1 schließen** nur ohne U2 und mit extern geregelten 5 V an J1.1. Ein Linearregler kann eine niedrigere Eingangsspannung nicht auf 5 V erhöhen. Der alte Aufdruck „3,6–9 V“ ist keine Spezifikation für diese Revision. Spannungsreserve, Verlustleistung und effektive Kapazität von C1/C2 unter Gleichspannung vor der Bauteilfreigabe prüfen.
- **JP2** bleibt für einen Teilnehmer offen. Am Master schaltet die Brücke R7 (früher RPD, 2,2 kΩ) als Pulldown an den Bus. Für einen Einzeltest braucht der Bus einen definierten Ruhepegel.
- **Messpunkte** sind TP1 V5_REG, TP2 TX (D6), TP3 ODB, TP4 RX (D7) und TP5 GND. Bei Versorgung über J1 zuerst ohne Modul die Spannung zwischen TP1 und TP5 sowie hinter D3 am Pad U1.14 prüfen. Zum Löten spannungsfrei machen. Für den Funktionstest mit Modul TX, ODB und RX vergleichen. Ohne weitere Sender sollte TX low einen hohen Buspegel und damit RX low erzeugen. Pegel, Flanken und Rücklesung mit der geplanten Buslast testen. Ohne XIAO fehlt die 3,3-V-Versorgung der Logik.

## Aufbau und Bibliotheken

46,54 × 26 mm einschließlich der zwei Montagelaschen, zwei Kupferlagen, 1,6 mm, vier M2-Bohrungen Ø 2,2 mm. H1 und H3 liegen gegenüber Rev. 1.2 um 2,54 mm weiter links, H2 und H4 sind unverändert. Zwischen den Laschen bleiben 15 mm für den USB-Stecker frei. Kupferflächen auf beiden Seiten liegen an GND. Für die linke Seite vor der Bestellung Schraubenkopf, Abstandshalter und USB-Stecker am realen Modul prüfen.

- Oben liegen die 18 SMD-Teile. J1 ist die von Hand zu lötende THT-Klemme Phoenix PT-1,5-3-3.5-H mit 3,50 mm Raster und 1,2 mm Bohrungen. Bei Ersatztypen Gehäuse, Drahtabgang und Bohrdurchmesser abgleichen.
- U1 flach auf die Unterseite löten, USB-C zum linken Rand der Platine (von oben gesehen). Alle 14 Randpads von Hand verlöten. Die sechs innen liegenden Zusatzpads 15–20 bleiben unbeschaltet und ohne Paste.
- Die beiden Bibliothekstabellen laden Symbol und Footprint aus **lib** relativ zu `${KIPRJMOD}`. Der Auszug aus Seeeds Bibliothek enthält nur XIAO-SAMD21-SMD. Die Kopie des Footprints hat 2,75 × 2 mm große Randpads, keine Pastenöffnungen, eine angepasste Platzbegrenzung und ein ausgerichtetes lokales STEP-Modell. Die gelieferten Originale unter ausgangsbasis/xiao bleiben unverändert.
- Alle anderen Symbole und Footprints stammen aus den Standardbibliotheken von KiCad 10. Die übrigen physischen Bauteile verwenden die installierten KiCad-STEP-Modelle unter `${KICAD10_3DMODEL_DIR}`. Bohrungen, Lötjumper und Messpads sind Teil der Leiterplatte. Beim Kopieren den gesamten Projektordner mitnehmen und auf dem Zielrechner die Standardbibliotheken einschließlich 3D installieren.
- Gegenüber dem begonnenen Schaltplan heißt der 100-nF-Kondensator am XIAO jetzt C3. R7 ersetzt den nicht nummerierten RPD. Das KiCad-Symbol MCP1703Ax-500xxTT wird mit dem Wert MCP1703AT-5002E/CB verwendet. Die Anschlussfolge für SOT-23A ist 1 GND, 2 VOUT, 3 VIN.

## JLCPCB-Bestückung

Die Zuordnungsvorschläge für alle 18 Positionen, die Anleitung für JLCPCB Tools und das Exportskript sind nur lokal verfügbar.

**Entwurf für den Prototyp.** Es gibt keine Fertigungsfreigabe und keinen Hardwaretest. In den Schaltplansymbolen sind Felder für LCSC, MPN und Spezifikation vorgesehen. Die LCSC-Felder sind noch leer.

Nach Änderungen zuerst ERC, PCB-Abgleich und DRC ausführen. Falls das Exportskript vorliegt, in PowerShell im Projektordner `.\export_jlcpcb.ps1` aufrufen. Das Skript liest die gespeicherten Dateien, vergleicht Referenzen, Werte und Gehäuse und aktualisiert **jlcpcb_entwurf/BOM.csv** und **CPL.csv**. Die beiden KiCad-Rohdateien dienen der Kontrolle. Die Positionsdaten verwenden den normalen KiCad-Ursprung in Millimetern. Gerber und Bohrdaten später mit demselben Ursprung erzeugen.

U1 und J1–J3 sind aus der SMT-Stückliste ausgeschlossen. Alle vier bleiben für die vollständige 3D-Darstellung im allgemeinen Positionsexport sichtbar. Beim manuellen Export der CPL deshalb **nur Vorderseite und nur SMD** wählen. Das Skript setzt beide Filter. Für diese Revision müssen die 18 Referenzen C1–C4, D1–D3, Q1–Q3, R1–R7 und U2 enthalten sein. Vor einer Bestellung die konkreten Teile und die Drehungen im Bestückungsvorschau-Bild abgleichen, besonders die Kathoden von D1 und D3 sowie Pin 1 von Q1–Q3 und U2.

[Seeed XIAO SAMD21](https://wiki.seeedstudio.com/Seeeduino-XIAO/) · [Microchip MCP1703A](https://www.microchip.com/en-us/product/MCP1703a) · [Datenblatt D2](https://assets.nexperia.com/documents/data-sheet/PESD5V0S1BA.pdf) · [JLCPCB Positionsdaten](https://jlcpcb.com/help/article/pick-place-file-for-pcb-assembly)

