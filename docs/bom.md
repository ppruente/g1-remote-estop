# Bill of materials

Parts for one pair: one sender and one receiver, built on two identical PCBs. Which part goes on
which board is described in [Assembly](assembly.md).

Order numbers are from our Digi-Key order; equivalent parts work as well. For parts marked
"any", any manufacturer will do.

## On the PCB

| Ref | Value | Package | Manufacturer part no. | Digi-Key no. | Sender | Receiver | Per pair |
|---|---|---|---|---|:-:|:-:|:-:|
| – | PCB `g1_remote_estop`, 65 × 36 mm, 2 layers, 1.6 mm | – | – | – | 1 | 1 | 2 |
| U2 | Seeed Studio XIAO ESP32C6 (pin headers included) | module | 113991254 | 1597-113991254-ND | 1 | 1 | 2 |
| U1 | PhotoMOS, 1 Form B (NC), 60 V | SMDIP-4 | AQY412EHAX | 255-6087-1-ND | – | 1 | 1 |
| Q1 | N-channel MOSFET, 30 V | SOT-23 | AO3400A | 4518-AO3400ACT-ND | 1 | – | 1 |
| D1 | LED green, 3 mm, diffused | THT | 151031VS06000 | 732-5008-ND | 1 | 1 | 2 |
| D2 | LED red, 3 mm, diffused | THT | 151031SS06000 | 732-5006-ND | 1 | 1 | 2 |
| D3 | 1N4148W | SOD-123 | 1N4148W | 1655-1N4148WCT-ND | 1 | – | 1 |
| R1, R2 | 200 kΩ, 0.1 % | 1206 | TNPW1206200KBEEA | TNP200KACCT-ND | 2 | – | 2 |
| R3, R4 | 120 Ω | 1206 | any | – | 2 | 2 | 4 |
| R5 | 100 kΩ | 1206 | any | – | 1 | – | 1 |
| R6 | 100 Ω | 1206 | any | – | 1 | – | 1 |
| R7 | 220 Ω | 1206 | any | – | – | 1 | 1 |
| R8 | 10 kΩ | 1206 | any | – | 1 | – | 1 |
| R9 | 1 kΩ | 1206 | any | – | 1 | – | 1 |
| C1, C3, C4 | 100 nF | 1206 | any | – | 3 | 1 | 4 |
| C2 | 10 µF | 0805 | any | – | 1 | 1 | 2 |
| SW1 | slide switch, SPDT | THT | SLW-1276864-4A-D | 2223-SLW-1276864-4A-D-ND | 1 | – | 1 |
| BZ1 | active buzzer, 3 V, e.g. [Reichelt](https://www.reichelt.de/de/de/shop/produkt/dc-signalgeber_85db_2300_hz_3_v-360872) | THT | Hitpoint PB12N23MPW03AQ | – | 1 | – | 1 |
| J1 | JST PH header, 2 pins, vertical | THT | B2B-PH-K-S | 455-1704-ND | 1 | – | 1 |
| J2, J3, J4 | pin header 1 × 2, 2.54 mm (optional, see below) | THT | any | – | 1 | 2 | 3 |

R1/R2 are 0.1 % because the battery thresholds depend on the divider ratio.

## Off the PCB

| Part | Per pair | Notes | Link |
|---|:-:|---|---|
| 2.4 GHz antenna with U.FL connector | 2 | the XIAO's onboard antenna is not usable | E.g. [JB-Computer](https://jb-computer.de/Delock-WiFi-6-Antenne-I-PEX-Inc-MHF-I-Stecker-45-50-dBi-omnidirektional-mit-Anschlusskabel-113-10-cm-FPC-intern-Klebemontage) | 
| Li-ion cell 3.7 V, 3000 mAh, with built-in protection circuit and JST PH plug | 1 | sender; check the polarity before connecting | E.g. [Reichelt](https://www.reichelt.de/de/de/shop/produkt/li-ion_akku_soldered_333286_3000_mah_3_7_v-373550) | 
| E-stop mushroom button with a normally closed (NC) contact | 1 | sender, on BTN_ESTOP (J4), one NC contact is used | E.g. [Reichelt](https://www.reichelt.de/de/de/shop/produkt/not-aus-schalter_yw_40_mm_2_nc-234555) |
| Enclosure | | 1x sender, 1x receiver; 3D-printed, see [cad/](../cad) |
| Wires to the robot (5 V on J2, E-stop input on J3) + heat-shrink tubing | | receiver | | 
| Connectors to robot PCB (GH1.25 connectors) | | 1x 2-Pin, 1x 4-Pin connector | E.g. [Amazon](https://amzn.eu/d/0bgSw7zm) |
| Stranded wire, 0.14 mm² | | button, switch, battery pads (J5/J6), robot | |
| M3 × 10 mm screws | 11 | 8 × sender, 3 × receiver | |
| Screws to attach the receiver to the robot's mounting bracket | 2 | check what fits your robot | |

Also needed: hot glue (secures the plugs on the robot's mainboard) and a small piece of foam
(holds the battery in place in the sender).

## Connectors and wires

The footprints of J2, J3 and J4 fit 2.54 mm pin headers, so connectors can be used. We used only
the battery connector J1 and soldered all other wires directly to the board: on a moving robot,
soldered wires cannot work loose. This matters most at J3. A loose wire there leaves the robot's
E-stop input open, and the E-stop no longer acts. A loose wire at J2 or J4 leads to STOP.
