# Open-Domus-Bus (OD-Bus) – Sensorknoten für Seeed Studio XIAO (4–16 V)

Kompakter, kostengünstiger und stromsparender Eindraht-Sensorknoten (passend zum **4–16-V-OD-Bus-Master**).  
Der Knoten verzichtet auf einen Operationsverstärker, da der lokale **5,0-V-LDO (`MCP1703A-5002`)** die Busspannung von 4–16 V bereits sauber auf maximal 5,0 V begrenzt und gleichzeitig den XIAO versorgt. Im Bus-Ruhezustand (`ODB = 0 V`) sperren alle Transistoren vollständig (**~2 µA** Gesamt-Ruhestrom des Interfaces inkl. LDO).

---

## 1. Schaltplan (KiCad-Vorlage)

```text
  J1: OD-Bus            1. VERSORGUNG (4–16 V -> 5 V -> XIAO)
  ┌──────────┐
  │ 1: V_BUS ┼───┬─────────[ IN   U1: MCP1703A-5002   OUT ]───┬───► +5V_REG
  │          │   │ C1      │      (SOT-89 / SOT-23)       │   │
  │          │  ═╧═ 1µF/25V│             GND              │  ═╧═ C2 (1µF/16V)
  │          │  GND        └──────────────┬───────────────┘  GND
  │          │                           GND                  │
  │          │                                               [D3: B5819W] (USB-Schutz)
  │          │                                                ├───► XIAO 5V (VBUS)
  │          │
  │          │          2. TX-STUFE (XIAO D6/TX -> ODB, Wired-OR)
  │          │                                               +5V_REG
  │          │                                                  ├───┐
  │          │                                              [R1 10k]│ E
  │          │          XIAO 3V3                                │  /
  │          │             │ (G)                                ├─┤  Q2: BC857C
  │          │          ┌──┴──┐                                 │  \
  │          │  XIAO D6 │ Q1  │ (D)                             │   │ C
  │          │   (TX) ──┤BSS138├───[R2: 10k]────────────────────┘   │
  │          │      (S) └─────┘                                     │
  │          │                                     D1: B5819W       │
  │          │                                       ┌──|◄──────────┘
  │          │                                       │
  │ 2: ODB   ┼───┬───────────────────────────────────┴──[R3: 470Ω]──┘
  │          │   │
  │          │   ├───|◄ D2: PESD5V0S1BA (Low-Cap TVS 5V)
  │          │   │   │
  │          │   │  GND
  │          │   │
  │          │   │      3. RX-STUFE (ODB -> XIAO D7/RX, hochohmig ~205–248 kΩ)
  │          │   │
  │          │   │                                           XIAO 3V3
  │          │   │                                              │
  │          │   │                                          [R6: 33k]
  │          │   │                                              │
  │          │   │                                              ├───► XIAO D7 (RX)
  │          │   │                                              │ C
  │          │   │                                             /
  │          │   └───[R4: 180k]──┬───────────────────────────┤  Q3: BC847C
  │          │                   │                             \
  │          │               [R5: 68k]                          │ E
  │          │                   │                              │
  │ 3: GND   ┼───────────────────┴─────────────────────────────┴───► XIAO GND
  └──────────┘                  GND
```

> **Wichtig:** Der zentrale Bus-Pull-Down **`R_PD`** wird auf dem Sensorknoten **nicht bestückt (DNI)**! Er sitzt ausschließlich einmalig im Busmaster.

---

## 2. Stückliste (BOM) – minimale Standardkomponenten

| Ref | Bauteil / Wert | Gehäuse (KiCad) | Menge | Funktion & Hinweis |
| :--- | :--- | :--- | :---: | :--- |
| **U0** | **Seeed Studio XIAO** *(SAMD21 / RP2040 / ESP32 / nRF52840 / MG24)* | XIAO Footprint (2×7 Pin) | 1 | `5V` = Eingang nach `D3`, `3V3` = Logikreferenz, `D6` = UART TX, `D7` = UART RX, `GND` = Masse |
| **U1** | **MCP1703A-5002E/MB** *(oder `/CB`)* | **SOT-89-3** *(alt. SOT-23A-3)* | 1 | 5,0-V-LDO bis **16 V** Eingang ($I_q = 2\ \mu\text{A}$). **SOT-89** empfohlen bei 12–16 V Busspannung! |
| **Q1** | **BSS138** | SOT-23 | 1 | Low-$V_{\text{th}}$ N-MOSFET in Gateschaltung (Gate an `3V3`, Source an `TX`, Drain an `R2`) |
| **Q2** | **BC857C** | SOT-23 | 1 | PNP-Bustreiber (Pin 1 `B`, Pin 2 `E` an `+5V_REG`, Pin 3 `C` an `D1`) |
| **Q3** | **BC847C** | SOT-23 | 1 | NPN-Empfänger (Pin 1 `B`, Pin 2 `E` an `GND`, Pin 3 `C` an `RX`/`R6`) |
| **D1, D3** | **B5819W** *(Low-$V_F$ Schottky)* | SOD-123 | 2 | `D1`: Rückfluss-/Wired-OR-Diode im TX-Pfad; `D3`: USB-Rückspeiseschutz zum XIAO `5V`-Pin |
| **D2** | **PESD5V0S1BA** *(Low-Cap TVS 5 V)* | SOD-323 | 1 | ESD-/Überspannungsschutz ($C_j < 30\text{ pF}$); Kathode an `ODB`, Anode an `GND` |
| **C1** | **1 µF / 25 V** *(X7R)* | 0603 / 0805 | 1 | Eingangskondensator für `U1` (mind. 25 V wegen DC-Bias bei 16 V) |
| **C2** | **1 µF / 16 V** *(X7R)* | 0603 | 1 | Ausgangskondensator für `U1` (stabilisiert `+5V_REG`) |
| **R1, R2** | **10 kΩ** *(1 %)* | 0603 | 2 | `R1`: B-E-Pull-up an `Q2`; `R2`: Basisstrombegrenzung `Q2` |
| **R3** | **470 Ω** *(1 %)* | 0603 | 1 | Kurzschluss-/Strombegrenzungswiderstand im TX-Pfad |
| **R4** | **180 kΩ** *(1 %)* | 0603 | 1 | RX-Eingangswiderstand (ergibt 205–248 kΩ Buslast, SDI-12-konform) |
| **R5** | **68 kΩ** *(1 %)* | 0603 | 1 | RX-Basis-Pulldown (Schaltschwelle $V_{\text{th}} \approx 2{,}19\text{ V}$ @ 25 °C) |
| **R6** | **33 kΩ** *(1 %)* | 0603 | 1 | RX-Pull-up gegen XIAO `3V3` |
| **J1** | **3-Pin Klemme / JST-XH** *(RM 2,54 / 3,5 mm)* | 1×3 Pin | 1 | Busanschluss (Pin 1: `V_BUS`, Pin 2: `ODB`, Pin 3: `GND` – identisch zum Master) |

---

## 3. Wichtige Hinweise für KiCad & Betrieb

1. **Betrieb bei 4,0 V Busspannung (Dropout-Verhalten):**
   Der `MCP1703A-5002` schaltet unter 5 V nicht ab, sondern geht verlustarm in den Durchlassbetrieb ($R_{\text{DS(on)}} \approx 1{,}3\ \Omega$). Bei $V_{\text{BUS}} = 4{,}0\text{ V}$ und 25 mA Last liegen hinter `D3` (B5819W, $V_F \approx 0{,}22\text{ V}$) noch rund **3,73 V** am XIAO-`5V`-Pin an – ausreichend für stabile 3,3 V am internen XIAO-Regler.
2. **Thermik bei 16 V Busspannung:**
   Bei 16 V Eingangsspannung fallen am LDO $11\text{ V}$ ab. Bei einem typischen Schlafknoten (kurze Mess-/Sendepulse à 20–30 mA) sind das ca. 250–330 mW. Wähle für `U1` daher bevorzugt das **SOT-89-Gehäuse** (`MCP1703A-5002E/MB`) mit einer kleinen Kupferfläche am mittleren Tab – das bleibt auch bei 16 V und längeren Aktivphasen kühl.
3. **Gleichzeitiges USB-Debugging:**
   Durch die Schottky-Diode **`D3`** kannst du den XIAO gefahrlos per USB-C am PC anschließen und flashen, während er am OD-Bus hängt – es fließt kein Strom vom USB-Port rückwärts in den LDO oder auf die Busversorgung.
4. **Wake-up aus dem Deep Sleep:**
   Konfiguriere den XIAO-Pin **`D7` (RX)** vor dem Schlafengehen als **GPIO-Interrupt auf fallende Flanke** (Bus-Weckpuls `0x00` zieht `ODB` auf High $\rightarrow$ `Q3` zieht `D7` auf Low).