# Assembly

You need two PCBs, assembled differently according to the role (sender or receiver). All parts are listed in the [BOM](bom.md).

| Part (silkscreen) | Sender | Receiver | Function |
|---|:-:|:-:|---|
| U2 | ✓ | ✓ | Seeed XIAO ESP32C6 with external U.FL antenna |
| D1 / D2 (ON / STATUS), R3 / R4 | ✓ | ✓ | LED "ON" (green) and "STATUS" (red), 120 Ω each |
| C2 / C3 | ✓ | ✓ | 10 µF / 100 nF on VDC |
| U1, R7 | – | ✓ | Panasonic AQY412EHAX PhotoMOS, 1 Form B (NC), 60 V, R_on ≤ 2.5 Ω, LED via R7 220 Ω |
| J2 (ROB_5V) | – | ✓ | 5 V from the robot |
| J3 (ROB_ESTOP) | – | ✓ | PhotoMOS output, potential-free, any polarity |
| J1 (BATT), SW1 | ✓ | – | battery connector (JST-PH) and on/off switch; SW1 disconnects the battery |
| J5 / J6 (+ / −) | ✓ | – | wires to the battery pads on the underside of the XIAO |
| R1 / R2 / C1 | ✓ | – | 200 kΩ / 200 kΩ divider VDC → A0, battery measurement |
| J4 (BTN_ESTOP) | ✓ | – | E-stop button, normally closed |
| R8 / R9 / C4 | ✓ | – | button input: 10 kΩ pull-up, 1 kΩ series, 100 nF filter |
| BZ1, Q1, R5, R6, D3 | ✓ | – | active 3 V buzzer, low-side switched by Q1 AO3400A (gate R6 100 Ω, pull-down R5 100 kΩ, flyback D3) |
| JP1 (JP_5V) | **open** | **closed** | solder jumper VDC ↔ XIAO 5 V pin; **do not close the jumper on the sender!** |

<p>
  <img src="../hardware/assembly_sender.png" alt="Sender assembly" width="35%">
  <img src="../hardware/assembly_receiver.png" alt="Receiver assembly" width="35%">
</p>

## Preparing the PCBs

1. Solder the SMD parts first, then the through-hole parts except for the XIAO ESP32C6 (U2),
   the switch (SW1) and the connectors (J1–J4). All footprints are hand-solder variants.
   Mind the polarity. The LEDs go on the bottom side of the PCB: push them in fully, flush with
   the PCB.
2. **JP1:** leave it open on the sender, bridge it with solder on the receiver. Check both with a
   multimeter.
3. **Sender only:**
   - Two short wires from J5 (+) and J6 (−) to the battery pads on the bottom side of the XIAO.
   - Add the battery connector (BATT / J1).
   - Connect the switch (SW1) with short wires (5 cm) instead of soldering it to the PCB: it sits
     in the bottom cover of the sender housing, where it is less likely to be switched
     unintentionally. Use pads 2 and 3 of SW1 on the PCB and connect them to the middle pin and
     one of the outer pins of the switch.
4. **XIAO (U2):** solder the XIAO onto the PCB with the pin headers that come with it.
5. **Antenna:** plug the U.FL antenna onto the XIAO. The firmware always uses the external
   antenna.

## Wiring

We soldered the wires directly to the boards (see
[Connectors and wires](bom.md#connectors-and-wires)) and insulated them with heat-shrink tubing.

Sender:
- **J4 (BTN_ESTOP):** one normally closed contact of the E-stop button, any polarity.
- **J1 (BATT):** the battery. JST PH plugs are sold with both polarities: plus must go to the pin
  marked "+". Check it before plugging the battery in.

Receiver: see details in the images below
- **J2 (ROB_5V):** 5 V ("+") and GND from the robot.
- **J3 (ROB_ESTOP):** the robot's E-stop input, any polarity.
- **Never connect USB and the robot's 5 V at the same time (JP1 ties them together).**
- Use some hot glue to make sure the cables stay attached to the robot mainboard.

<p>
  <img src="wiring_robot_mainboard.jpg" alt="Wiring to the robot mainboard" width="47%">
  <img src="cables.jpeg" alt="Cables" width="27.3%">
  <img src="receiver.jpeg" alt="Receiver" width="22.7%">
</p>

## Enclosures

Print each part in [cad/](../cad) once.

**Sender** (see the animation below):

1. Connect the E-stop button to BTN_ESTOP (J4) on the PCB, fit the button into the sender top
   cover and attach the cover to the main housing with M3 screws.
2. Insert the PCB and secure it with the two retainers.
3. Slide in the battery from the bottom side and use a small piece of foam so that it cannot move.
4. Attach the antenna to the inside of the housing, on the narrow side (not where the XIAO or the
   battery sit).
5. Insert the on/off switch into the bottom cover and secure it with the switch bracket
   (M3 screws).
6. Attach the bottom cover to the main housing (M3 screws).

<p>
  <img src="sender_assembly.gif" alt="Sender assembly animation" width="600">
</p>

**Receiver:**

- Use the strain relief in the cover to secure the cables.
- Join the top and bottom covers with M3 screws.
- Attach the receiver to the cable mounting bracket on the robot's left shoulder.
- Connect the two plugs to the robot's mainboard.

## Before first use

Follow [Bringing up a new pair](../README.md#bringing-up-a-new-pair) in the README.
