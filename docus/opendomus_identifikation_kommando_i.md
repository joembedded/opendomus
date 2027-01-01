# OpenDomus (OD-Bus) – Identifikation (Kommando `I`)

**OpenDomus V0.3 · 01.01.2027** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT-Lizenz](../ausgangsbasis/opendomus-od-bus/LICENSE)

[Layer 2](opendomus_protokollspezifikation_layer_2_framing_timing.md) · [Bus-Scan](opendomus_busscan_arbitrierung.md) · [User-Parameter](opendomus_user_einstellungen_kommando_u.md)

## 1. Zweck & Übersicht

Das Kommando **`I`** (*Identification*) liefert Geräteinformationen, die 64-Bit-Kennung des Knotens (OD-MAC), die implementierte OpenDomus-Protokollversion und die konfigurierten Sicherheitsstufen eines Knotens.

Das Kommando kann ohne Parameter (`I`) oder mit einer nachgestellten Ziffer (`I0` bis `I9`) aufgerufen werden. Ein Aufruf ohne Ziffer entspricht dabei immer implizit **`I0`**.

| Kommando | Bedeutung | Rückgabewert (Payload) | Status |
| :--- | :--- | :--- | :--- |
| **`I`** / **`I0`** | Gerätebeschreibung & Firmware | `<Beschreibung>,<Firmware-Version>` | definiert |
| **`I1`** | OD-MAC und implementierte Protokollversion | `<MAC>,P<X>.<Y>` | definiert |
| **`I2`** | Konfigurierte Security Levels | `<SecLevel1>,<SecLevel2>` | definiert |
| **`I3` – `I9`** | Spezialparameter | – | reserviert, bei Einzelanfrage `E,2` |

### Kurzadresse des Knotens

In der Anfrage bezeichnet `<Zieladresse>` die Kurzadresse, die direkte MAC-Adresse oder `?` für Broadcast. In jeder Antwort steht direkt nach `>` die aktuelle `<Kurzadresse>` des Knotens. Sie ist ab Werk `0` und lässt sich über den [User-Parameter `U0`](opendomus_user_einstellungen_kommando_u.md) ändern.

### Warum zeigt `I2` die Werte von `U0` bis `U2` noch einmal an?

Der Knoten speichert die Kurzadresse und beide Prüflängen jeweils nur einmal. Die doppelte Abfragemöglichkeit ist beabsichtigt. Mit [`U`](opendomus_user_einstellungen_kommando_u.md) lässt sich jeder Parameter einzeln lesen und ändern. Für die Inbetriebnahme fasst `I2` alle drei aktuellen Werte in einer Zeile zusammen. So kann der Master die erforderlichen Prüflängen ermitteln, bevor er die erste Messung oder Konfiguration anfordert.

Bei einem einzelnen Teilnehmer funktioniert das auch ohne bekannte Kurzadresse und ohne Prüfsumme.

```text
$?I2<CR>
>0I2,3,12<CR>
```

| Teil der Antwort | Gespeicherter Parameter | Bedeutung |
| --- | --- | --- |
| `0` direkt nach `>` | `U0` | Kurzadresse |
| `3` nach `I2,` | `U1` | Mindestzahl der Prüfbytes für Klasse 1 |
| `12` im letzten Feld | `U2` | Mindestzahl der Prüfbytes für Klasse 2 |

Bei mehreren Teilnehmern die Kurzadresse oder MAC als Ziel verwenden. Eine gültige `I`-Anfrage beendet eine laufende Messung am angesprochenen Knoten. Eine Anfrage an `?` betrifft alle empfangenden Knoten. Beachte die [Abbruchregel](protocol_contract.md#4-empfang-und-abbruch). Das Kommando `I` allein entspricht `I0` und liefert Gerätebeschreibung und Firmware. Für die Übersicht über die Prüflängen ist ausdrücklich `I2` vorgesehen.

### Integritätsprüfung (BLAKE2s)

Alle `I`-Anfragen gehören zur **Sicherheitsklasse 0**. Die folgenden Beispiele zeigen den Betrieb ohne Tag. Ein optionaler Tag muss gültig sein und 2 bis 16 Prüfbytes umfassen. Die Antwort trägt dann gemäß Layer 2 mindestens dieselbe Anzahl Prüfbytes. Der XIAO übernimmt die Länge der Anfrage.

---

## 2. Detailbeschreibung der Unterkommandos

### `I` bzw. `I0` – Gerätebeschreibung & Firmware-Version

Das Antwortkommando lautet sowohl bei `I` als auch bei `I0` immer `I0`. Es folgen die Gerätebeschreibung und die Firmware-Version als zwei durch Komma getrennte Felder. Innerhalb der Felder sind keine Kommas zulässig. Beim aktuellen XIAO lautet der Inhalt `I0,XIAO-SAMD21-ODB,V0.3`. Die Firmware-Version `V0.3` und die Protokollversion `P0.3` sind getrennte Angaben.

**Syntax**

```text
Anfrage:  $<Zieladresse>I<CR>     oder    $<Zieladresse>I0<CR>
Antwort:  ><Kurzadresse>I0,<Beschreibung>,<Version><CR>
```

**Beispiele**

```text
Master -> Knoten 3:   $3I<CR>
Knoten 3 -> Master:   >3I0,Test-Sensor-ODB,V0.3<CR>

Fabrikneuer Knoten mit bekannter OD-MAC
Master -> Knoten 0:   $#0123456789abcdefI<CR>
Knoten 0 -> Master:   >0I0,Test-Sensor-ODB,V0.3<CR>

Broadcast bei einem einzelnen Sensor
Master -> Broadcast:  $?I<CR>
Knoten 3 -> Master:   >3I0,Test-Sensor-ODB,V0.3<CR>
```

---

### `I1` – OD-MAC und OpenDomus-Protokollversion

Das erste Feld enthält die 64-Bit-MAC-Adresse des Knotens als genau 16 Hexziffern (`0–9`, `a–f`) ohne vorangestelltes `#`. Führende Nullen bleiben erhalten. Die OD-MAC muss auf dem Bus eindeutig und über Neustarts hinweg stabil sein. Der [XIAO](../code/arduino/xiao_samd21_test/README.md#protokoll-und-gerätekennung) leitet sie aus der 128-Bit-Seriennummer des SAMD21 ab.

Nach der MAC-Adresse folgt, durch ein Komma getrennt, die **OpenDomus-Protokollversion**, die der Knoten implementiert. Das Format ist `P<X>.<Y>` mit einem großen `P`, der dezimalen Hauptversion `X`, einem Punkt und der dezimalen Nebenversion `Y`. Die Firmware-Version wird separat mit `I0` abgefragt.

**Syntax**

```text
Anfrage:  $<Zieladresse>I1<CR>
Antwort:  ><Kurzadresse>I1,<MAC>,P<X>.<Y><CR>
```

**Beispiel**

```text
Master -> Knoten 3:   $3I1<CR>
Knoten 3 -> Master:   >3I1,0123456789abcdef,P0.3<CR>
```

Knoten `3` hat die MAC-Adresse `0123456789abcdef` und implementiert Version `0.3` des OpenDomus-Protokolls.

---

### `I2` – Security Levels (BLAKE2s-Mindestlängen)

Liefert die auf dem Knoten hinterlegten **Security Levels**, die festlegen, wie viele Bytes die BLAKE2s-Prüfsumme für die jeweilige Kommandoklasse mindestens umfassen muss.

**Syntax**

```text
Anfrage:  $<Zieladresse>I2<CR>
Antwort:  ><Kurzadresse>I2,<SecLevel1>,<SecLevel2><CR>
```

#### Bedeutung der Sicherheitsklassen
| Klasse | Rückgabefeld | Anwendungsbereich | Typische Werte (Bytes) |
| :--- | :--- | :--- | :--- |
| **Klasse 0** | *(implizit 0)* | Identifikation mit `I`, Bus-Scan mit `?A` und Stopp mit `T` | `0` (keine Prüfsumme nötig) |
| **Klasse 1** | `<SecLevel1>` | Alle [Messkommandos](opendomus_mess_kommandos_mrsd.md) einschließlich stiller Messung und Registerabruf (`M`, `R`, `S`, `D`) | `0` (Test), `2` oder `3` *(Empfehlung: `3`)* |
| **Klasse 2** | `<SecLevel2>` | Lesen und Schreiben mit `U` | `8` bis `16` *(Empfehlung: `12`)* |

Die Werte von `U1` und `U2` sind zwischen 0 und 16 einstellbar. Bei 1 ist ein Tag mit mindestens zwei Prüfbytes nötig. `U2=0` erlaubt das Lesen von `U` ohne Tag. Beim Schreiben gilt immer `max(2, U2)` mit dem bisherigen Wert von `U2`. Für [`X`](opendomus_aktoren_kommando_x.md) wählt die Anwendung die Mindestlänge pro Funktion. Aus `I2` allein kann der Master daher keine allgemeine Mindestlänge für `X` ableiten. Eine Prüfsumme ohne Schlüssel authentifiziert den Absender nicht.

**Beispiel**

```text
Master -> Knoten 3:   $3I2<CR>
Knoten 3 -> Master:   >3I2,3,12<CR>
```
*Interpretation:* Knoten 3 verlangt für Messkommandos (Klasse 1) mindestens **3 Bytes** BLAKE2s und für Konfigurationskommandos (Klasse 2) mindestens **12 Bytes** BLAKE2s.

---

### `I3` bis `I9` – Reservierte Spezialparameter

Die Unterkommandos `I3` bis `I9` sind für zukünftige Erweiterungen (z. B. Kanalanzahl, Hardware-Revision, Versorgungsspannung oder Funktionsprofile) reserviert und derzeit noch unbelegt. Bei einer Einzelanfrage an Kurzadresse oder MAC ergeben die reservierten Indizes [`E,2`](protocol_contract.md#10-fehler). Andere Zusätze wie `I10` ergeben `E,12`. Bei einem Broadcast bleibt der Knoten in beiden Fällen stumm.
