# g1-remote-estop

Wireless emergency stop for the Unitree G1 humanoid robot. A battery-powered hand-held sender with 
a mushroom button talks over ESP-NOW to a receiver on the robot. The receiver drives the robot's built-in
E-stop input through a normally-closed PhotoMOS relay. Sender and receiver use the same small PCB with a
Seeed XIAO ESP32C6, assembled differently. Pressing the button puts the G1 into damped mode, tested both
in normal operation with the Unitree locomotion controller and in debug/development mode.

The robot will also go into damped mode when the sender is switched off or its battery runs empty, 
the radio link drops for more than 1 s, or one of the devices restarts unexpectedly. Getting back to RUN 
always takes a deliberate restart of the robot and the sender.

Tested on a Unitree G1 EDU U6.

<p>
  <img src="docs/demo.gif" alt="Demo: the button puts the G1 into damped mode" width="41%" align="left">
  <img src="docs/sender_and_receiver.jpg" alt="Sender and receiver" width="58%" align="right">
  <img src="docs/receiver_mounted.jpeg" alt="Receiver mounted on the robot" width="58%" align="right" vspace="8">
  <br clear="all">
</p>

This repository contains the firmware, the KiCad project of the PCB, the 3D-printed enclosures,
the assembly instructions and the tests to run before using it on a robot.

> **Not safety-certified (no SIL/PL).** This is a research prototype for lab use. The G1 has no
> built-in emergency stop button: always keep the Unitree remote control within reach. It was tested only on
> our own G1. Other robots or robot firmware versions may behave differently. Anyone who builds or 
> uses it does so at their own risk and is responsible for their own risk assessment.
> Firmware and hardware design are provided "as is", without warranty of any kind. The authors
> and copyright holders accept no liability for damage, injury or loss resulting from their use
> (see the [license](LICENSE)). This project is not affiliated with or endorsed by Unitree
> Robotics.

## How it works

```
 Hand-held sender                              Receiver (robot's left shoulder)
 ┌───────────────────────────┐   ESP-NOW      ┌──────────────────────────────┐
 │ XIAO ESP32C6              │   heartbeat    │ XIAO ESP32C6                 │
 │ mushroom button (NC) (J4) │ ─────────────► │ D4 ─ 220 Ω ─ PhotoMOS (NC)   │── J3 ──► G1 E-stop input
 │ Li-ion 3000 mAh           │   every 20 ms  │ 5 V from the robot           │   (closed = damped mode)
 └───────────────────────────┘ ◄───────────── └──────────────────────────────┘
                                status (display only)
```

- The PhotoMOS contact is **normally closed**: unpowered or D4 LOW = contact closed = **STOP**.
  Only an active RUN decision of the receiver opens it.
- **G1 side:** we do not know the exact circuit of the E-stop input on the G1's mainboard. What we 
  know from testing: closing the contact puts the G1 into **damped mode**, both in the normal 
  Unitree mode (with the remote control) and in the debug/development mode.
- The sender sends a heartbeat every 20 ms with its state (RUN/STOP), a random session id (new on 
  every power-on) and a sequence number.
- **Sender:** once it has sent STOP (button, broken cable, empty battery, implausible battery
  reading, reset other than power-on), it sends **only STOP until it is switched off**.
- **Receiver:**
  - follows the **first session that sends RUN**, no matter which device was switched on first;
  - on a STOP packet, **1 s** without valid packets, a different session or an error it goes to
    STOP and stays there **until the receiver itself restarts** (i.e. the robot is restarted);
  - after a reset other than power-on (watchdog, crash) it stays STOP until it is power-cycled.
- **Reset after an emergency stop:** restart the robot (this restarts the receiver) and switch
  the sender off and on, in any order. The G1 stays in damped mode until it is restarted anyway.
- **Forgotten sender:** if no receiver answers for 10 min, the sender beeps for 5 s and goes 
  into deep sleep with all LEDs off. Switch it off and on to use it again (with USB connected, 
  unplug USB as well).
- **Charging:** through the XIAO's USB-C port, only with the sender switched on (SW1 connects the
  battery to the XIAO). There is no charge indicator. Without a receiver the sender goes to deep
  sleep after 10 min; charging continues.

### LEDs and buzzer

Both devices use the same LED meaning.

| LED | Pattern | Meaning |
|---|---|---|
| ON (green) | on | powered, battery ok |
| ON (green) | slow blink (1 Hz) | battery low (sender only) |
| STATUS (red) | slow blink (1 Hz) | RUN (sender sends RUN, receiver reports RUN) |
| STATUS (red) | on | STOP |
| STATUS (red) | fast blink | no link (takes precedence) |

| Buzzer (sender only) | Meaning |
|---|---|
| 1 × short at power-on | started, RUN possible |
| 3 × short | RUN ended (button, receiver locked, link lost) or the sender started in STOP |
| 1 × short, once | battery below 3500 mV (about 3 h left before STOP) |
| 1 × short every 5 min | battery below 3400 mV (about 45 min left before STOP) |
| 2 × short every 3 s | weak signal (mean RSSI below −70 dBm), only in RUN |
| 1 × long (5 s) | no receiver for 10 min: the sender goes to sleep (all LEDs off) |

Below 3350 mV the sender latches STOP.

## Hardware and assembly

One PCB (65 × 36 mm, 2 layers, 1.6 mm thick) for both roles, assembled differently. The KiCad 10 project and the
schematic as PDF are in [hardware/](hardware/), the parts list with values and order numbers is
in [docs/bom.md](docs/bom.md), the assembly steps in [docs/assembly.md](docs/assembly.md).
Connectors and the jumper carry a function label on the silkscreen instead of their designator.
Apart from the battery connector J1 we soldered the wires directly to the board (see assembly
instructions).

### Safety when testing

1. **Receiver: never connect USB and the robot's 5 V at the same time.** With JP1 closed the
   XIAO's USB 5 V is tied directly to J2 – there is no diode.
2. Test without the robot first. Measure resistance across J3 in both RUN and STOP.

## Repository layout

```
firmware/                Arduino sketchbook folder
  EStopSender/           hand-held sender
  EStopReceiver/         receiver on the robot
  EStopHwTest/           hardware test for freshly assembled boards (never on the robot)
  libraries/EStopCore/   core logic in pure C++17 (protocol, state machines, display)
  libraries/EStopHal/    hardware layer (pins, ESP-NOW, I/O, watchdog)
hardware/                KiCad 10 project (schematic, PCB, libraries), schematic as PDF,
                         assembly images
cad/                     enclosure parts for 3D printing (STEP)
docs/bom.md              bill of materials
docs/assembly.md         soldering, wiring, enclosure
docs/test-cases.md       tests before using it on the robot
```

## Building

Built and flashed with Arduino IDE 2.

| | |
|---|---|
| Arduino-ESP32 core | **esp32 by Espressif, version 3.3.12** – the firmware was tested only with this version; with any other version, repeat the tests in [docs/test-cases.md](docs/test-cases.md) |
| Board | XIAO_ESP32C6 (not "ESP32 Family Device") |
| Board option | *USB CDC On Boot: Enabled*, everything else default |
| Board manager URL | `https://espressif.github.io/arduino-esp32/package_esp32_index.json` |

Set *File → Preferences → Sketchbook location* to the `firmware/` folder of this repository, so
the IDE finds the libraries in `firmware/libraries/`. The IDE offers core updates: check the
installed version before flashing.

## Bringing up a new pair

1. **Hardware test:** flash `EStopHwTest` to each board and open the serial monitor
   (115200 baud). Keys `1`–`4` switch LED ON, LED STATUS, buzzer and D4; the board prints A0,
   VDC and D5 once per second. Expected results are listed at the top of the sketch.
2. **Pairing:** the hardware test prints each board's Wi-Fi MAC address. Copy
   `firmware/libraries/EStopHal/src/pairing_local.example.h` to `pairing_local.h` in the same
   folder and enter both addresses. `pairing_local.h` is git-ignored.
3. **Firmware:** flash `EStopSender` and `EStopReceiver`. Both print one status line per second.
4. **Behaviour:** run the tests in [docs/test-cases.md](docs/test-cases.md) with a multimeter at J3, 
   then connect the robot.

After flashing, a board restarts with a reset that is not a power-on, so both firmwares stay in
STOP on purpose: switch the sender off completely (SW1 off **and** USB unplugged) and on again,
and unplug and replug the receiver.

Settings such as the Wi-Fi channel and the battery thresholds are in
`firmware/libraries/EStopCore/src/config.h`.

## Design decisions

- **Lab use, no attacker model.** No encryption and no extra checksums: the Wi-Fi hardware
  drops corrupted frames (CRC-32), and the receiver accepts only the paired sender's MAC address.
- **Timeout 1 s.** Short radio dropouts do not stop the robot. While the link is up, the button
  stops within one heartbeat (≤ 20 ms plus PhotoMOS switching time).
- **First session wins, one session per receiver run.** The devices can be switched on in any
  order. After any STOP the robot has to be restarted anyway, so the receiver simply stays
  STOP until it restarts.
- **Status packet back to the sender** is for the display only. RUN/STOP is decided by the
  receiver alone.
- **Battery thresholds** (3500 / 3400 / 3350 mV) come from a discharge measurement of the
  running sender: 2 h 10 min from the warning to the alarm, 45 min from the alarm to STOP, and
  about 1 h 45 min of reserve after STOP before the XIAO browns out.
- **Deep sleep of a forgotten sender** without a wake-up source: only a power-on starts it
  again, so the start checks and the new session id apply as usual. Sleeping only stops the
  heartbeat, which a receiver treats as a timeout (STOP).

## License

[MIT](LICENSE) – Copyright (c) 2026 Philipp Prünte, Institute of Aircraft Production Technology
(IFPT), Hamburg University of Technology (TUHH). This covers the firmware, the hardware design,
the enclosure (`cad/`) and the documentation including the images.

Exceptions:

- The TUHH and IFPT logos on the silkscreen are not covered by the MIT license.
- The XIAO footprint in `hardware/libraries/` comes from Seeed's
  [OSHW-XIAO-Series](https://github.com/Seeed-Studio/OSHW-XIAO-Series) (MIT, see
  [LICENSE-Seeed](hardware/libraries/LICENSE-Seeed)).
- `Custom_Parts` contains parts adapted from the KiCad libraries (CC-BY-SA 4.0 with the KiCad
  library exception for designs).
