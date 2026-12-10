# Test cases

Run these tests for every new board pair and after every firmware change, before the E-stop is
used on the robot.

**Setup:**
- Use a multimeter at J3 to measure resistance (closed = STOP, open = RUN)
- Run the receiver on USB at the lab bench. "Restart the receiver" means unplug and replug its
  power.

## Hardware (sketch `EStopHwTest`)

| Check | Expected |
|---|---|
| VDC (sender, battery, SW1 on) | battery voltage ±3 % |
| D5 (sender), button connected and released | LOW |
| D5 (sender), button pressed | HIGH |
| LED ON, LED STATUS, buzzer | switch as commanded |
| D4 LOW (receiver) | J3 closed, < 3 Ω |
| D4 HIGH (receiver) | J3 open |
| J3 at power-up and reset (oscilloscope) | never opens |

## Radio (`EStopSender` / `EStopReceiver`)

Read the values from the receiver's status line (`rssi=`, `lost=`).

| Check | Expected |
|---|---|
| Distance ≈ 1 m | RSSI better than −50 dBm, `lost=0` |
| Walk through the whole working area, also with your back to the robot | the weak-signal beep (2 × every 3 s) comes before packets get lost |

## Behaviour

| No. | Test | Expected |
|---|---|---|
| 1 | Press the button | STOP |
| 2 | Press and release the button | **stays STOP** |
| 3 | Button pressed while switching the sender on | STOP |
| 4 | Switch the sender off / unplug its battery | STOP within 1 s |
| 5 | Sender out of range / in a metal box | STOP within 1 s |
| 6 | Link returns with the same session | **stays STOP** |
| 7 | After a STOP: restart the receiver and switch the sender off and on, in any order | RUN |
| 8 | Receiver unpowered | STOP |
| 9 | Receiver watchdog reset (key `w`) | **stays STOP** until the receiver is power-cycled |
| 10 | Sender watchdog reset (key `w`) | STOP (sender starts STOP latched) |
| 11 | Unpaired sender sends RUN | ignored |
| 12 | Battery voltage below `BATT_STOP_MV` (lab supply at J1) | STOP |
| 13 | Sender right after flashing (no power-on) | STOP until switched off and on |
| 14 | Sender on first, receiver switched on afterwards | RUN |
| 15 | Restart the receiver while the sender sends RUN | STOP while unpowered, RUN again after boot |
| 16 | Restart the receiver while the sender is STOP latched | receiver waits (STOP); sender off and on → RUN |
| 17 | Sender on, receiver off for 10 min | 5 s beep, then all sender LEDs off; sender off and on → normal start |
| 18 | Sender and receiver on for more than 10 min (RUN, then STOP after the button) | the sender does not go to sleep |

## On the robot

Before each use: bring the system into RUN, press the button and check that the G1 goes into
damped mode. Only this test shows that J3 is really connected to the robot's E-stop input.
