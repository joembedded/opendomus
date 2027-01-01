# OpenDomus 8 × 1-Wire · SMD-Bestückung Rev. 1.0

Die 25 Positionen sind in Schaltplan und Leiterplatte mit LCSC-Nummer und Herstellerteilenummer hinterlegt. Die Nummern verlinken auf die jeweiligen Katalogeinträge. Verfügbarkeit und Bestückungsklasse vor Bestellung prüfen.

| Referenzen | Wert oder Typ | LCSC | Hersteller | Hersteller-Teilenummer | Gehäuse |
| --- | --- | --- | --- | --- | --- |
| C1, C2 | 1 µF · 25 V · X5R | [C5673](https://www.lcsc.com/product-detail/C5673.html) | Samsung Electro-Mechanics | CL10A105KA8NNNC | 0603 |
| C3, C4 | 100 nF · 50 V · X7R | [C14663](https://www.lcsc.com/product-detail/C14663.html) | YAGEO | CC0603KRX7R9BB104 | 0603 |
| D1, D3 | BAT54WS | [C124205](https://www.lcsc.com/product-detail/C124205.html) | Diodes Incorporated | BAT54WS-7-F | SOD-323 |
| D2 | PESD5V0S1BA | [C19224](https://www.lcsc.com/product-detail/C19224.html) | Nexperia | PESD5V0S1BA,115 | SOD-323 |
| Q1 | BC857C | [C8666](https://www.lcsc.com/product-detail/C8666.html) | Nexperia | BC857C,215 | SOT-23 |
| Q2 | BC847C | [C8664](https://www.lcsc.com/product-detail/C8664.html) | Nexperia | BC847C,215 | SOT-23 |
| Q3 | BSS138 | [C40912](https://www.lcsc.com/product-detail/C40912.html) | Diodes Incorporated | BSS138-7-F | SOT-23 |
| R1 | 68 kΩ · 1 % | [C23231](https://www.lcsc.com/product-detail/C23231.html) | UNI-ROYAL(Uniroyal Elec) | 0603WAF6802T5E | 0603 |
| R2, R4, R6 | 33 kΩ · 1 % | [C4216](https://www.lcsc.com/product-detail/C4216.html) | UNI-ROYAL(Uniroyal Elec) | 0603WAF3302T5E | 0603 |
| R3 | 22 kΩ · 1 % | [C31850](https://www.lcsc.com/product-detail/C31850.html) | UNI-ROYAL(Uniroyal Elec) | 0603WAF2202T5E | 0603 |
| R5 | 470 Ω · 1 % | [C23179](https://www.lcsc.com/product-detail/C23179.html) | UNI-ROYAL(Uniroyal Elec) | 0603WAF4700T5E | 0603 |
| R8–R15 | 1,5 kΩ · 1 % | [C22843](https://www.lcsc.com/product-detail/C22843.html) | UNI-ROYAL | 0603WAF1501T5E | 0603 |
| U2 | 5 V · SOT-23A | [C144342](https://www.lcsc.com/product-detail/C144342.html) | Microchip Tech | MCP1703AT-5002E/CB | SOT-23A-3 |

## Kontrolle vor der Bestellung

- Mit [export_jlcpcb.ps1](export_jlcpcb.ps1) exportieren. Die Stückliste enthält je Position eine Zeile. Nur die Oberseite maschinell bestücken. U1 sowie J1 und J4–J11 sind Handlötteile.
- C1 und C2 haben nominell 1 µF bei 25 V Spannungsfestigkeit. Die effektive Kapazität bei Betriebsspannung für den Regler prüfen. JP1 bei bestücktem U2 offen lassen.
- Die CPL übernimmt die KiCad-Winkel. Den [Hinweis von JLCPCB zur Orientierung](https://jlcpcb.com/help/article/pcb-assembly-faqs-part-2) beachten. In der Vorschau mit der [Oberseite](ansichten/top.png) vergleichen. USB-C liegt links und J1 rechts.

| Bauteil | Orientierung im Layout, von oben gesehen |
| --- | --- |
| D1 | Kathode unten, Richtung D2 |
| D3 | Kathode links, Richtung USB-C |
| D2 | Bidirektionale TVS-Diode |
| Q1, Q3, U2 | Pin 1 links oben, Einzelanschluss rechts |
| Q2 | Pin 1 rechts unten, Einzelanschluss links |

[Plugin und Bedienungsanleitung](https://github.com/Bouni/kicad-jlcpcb-tools/tree/2026.12.10) · [JLCPCB-Bauteilsuche](https://jlcpcb.com/parts)
