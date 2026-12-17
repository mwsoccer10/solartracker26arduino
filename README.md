# Arduino Solar Tracker

An Arduino Uno compares four light sensors and drives two motors through relay pairs to aim a panel left, right, up or down. Each axis can track automatically or be controlled from a USB serial terminal.

## Terminal help

Type `help` in PuTTY or send `help` from a Bluetooth serial app at 9600 baud. Enter is optional. The tracker prints the README text from firmware, including the wiring tables. Open the repository for photos and diagrams. Allow about 16 seconds for the full text. Use terminal scrollback to review it.

Status reports pause during help and resume afterward. Tracking continues in its current mode. Press Space or `s` to stop both DC axes and cancel the printout. To read with the motors stopped, press Space before typing `help`.

**Horizontal tracking now uses `x` or `h` followed by Enter.** A lone `h` waits for more input so typing `help` cannot start a motor. For a Bluetooth button that sends a single character, use `x`.

## Upload and first power-up

After editing this README, run `sh update-help.sh` in Git Bash from the repository root before compiling to refresh the embedded copy in `Solar_Tracking/ReadmeHelp.h`.

1. Leave motor power disconnected while checking the wiring and relay directions. **Both axes start in automatic mode on every reset**, including after an upload.
2. Open [Solar_Tracking.ino](Solar_Tracking/Solar_Tracking.ino) in the Arduino IDE. The separate servo calibration sketch is for centering hobby servos.
3. Disconnect the HC-05 from D0/D1 before uploading. Select **Arduino Uno** and the board's USB port. Close any serial terminal using that port and click **Upload**. Install the Arduino `Servo` library in Library Manager if needed. The AVR core supplies `Wire`.
4. Open a serial terminal at **9600 baud**. Press **Space** to enter manual mode on both axes. Check the switch readings and relay assignments below before connecting motor power.

## Tracker wiring

| Sensor position | Uno analog input | Serial label |
| --- | --- | --- |
| Top left | A0 | TL |
| Top right | A1 | TR |
| Bottom left | A2 | BL |
| Bottom right | A3 | BR |

| Direction | Relay input | Limit switch input |
| --- | --- | --- |
| Left | D4 | D8 |
| Right | D7 | D9 |
| Up | D2 | D11 |
| Down | D3 | D10 |

D5 and D6 drive the horizontal and vertical sensor servos respectively. Both start at 90° so the sensor faces straight out from the panel. Manual servo jogging changes this aim. Automatic tracking centers the sensor and uses the DC motors to steer the panel.

Wire each limit switch between its input and GND using COM and NC. The input uses an internal pull-up. Press each switch and confirm that only its direction changes from `closed` to `open/blocked` in the serial report. A disconnected switch wire also blocks that direction.

### DC motor relay board

![Four-channel Songle relay board with trigger jumpers at upper right and motor contacts along the bottom](dcmotorrelay.jpg)

The board carries four Songle `SRD-12VDC-SL-C` relays. The **12 V DC** marking describes the relay coils. Check the board's supply and trigger input specifications separately before connecting the Uno. Keep D0 and D1 free for serial communication.

**Check the trigger jumpers before connecting motor power.** The jumpers appear to bridge `Com` and `High` in the photo. The sketch uses `relayOn = LOW`, so with power off, verify that all four jumpers bridge `Com` and `Low` for active-low operation. The jumper bank's `Com` labels are separate from the motor contacts below.

With the board oriented as pictured, the bottom screw terminals run from **channel 4 on the left to channel 1 on the right**. Each group reads `NO`, `COM`, `NC` from left to right.

#### Where power enters

In the [installed photo](relaywiring.jpg), the supply below the purple wire on the **right** powers the relay board and coils. The contacts on the **left** act as switches. They receive no motor power through the board. A relay can click while the motor receives no voltage.

With all power off, remove any motor-wire links between NC and COM. Each motor needs just two leads, one to each COM of its pair. Before connecting supply wires, check that no motor lead remains on NO or NC and no bare strands protrude from the terminals.

If both motors are rated for 12 V and the supply can handle their combined starting current plus the relay board, one supply can feed both circuits. Split the wiring at the source. Keep the board power connection and run a separate fused motor branch to the left contacts as shown below. Otherwise use a suitable motor supply.

#### Identify the relay pairs

In the [installed board photo](relaywiring.jpg), the motor terminals run down the **left edge**. Read each three-screw group from top to bottom as **NO, COM, NC**. The middle screw is always COM.

| Position in installed photo | Channels, top to bottom | Motor | Uno commands |
| --- | --- | --- | --- |
| Top two relays | K4, K3 | Vertical | Up D2, down D3 |
| Bottom two relays | K2, K1 | Horizontal | Right D7, left D4 |

The pairs are confirmed. Verify the individual direction within each pair before using the example below. The installed photo shows the board orientation only. Some wire ends are hidden, so do not use the wire colors to identify supply polarity.

Each two-wire DC motor needs two relays, one for each motor lead. **Both motor wires go to COM terminals on different relays.** Neither motor wire connects directly to the supply because each wire must switch between positive and negative to reverse the motor.

The photo shows the terminal labels but does not establish which Uno pin drives each channel. With motor power disconnected, press Space and then `m` in the serial terminal to select DC control. With all limits closed, hold `l`, `r`, `u` and `d` one at a time. Record the channel that clicks for each command. Only one relay should activate at a time during this test. Press Space to confirm all four release.

#### Connect the motor leads and supply

**Disconnect all power before changing wires.** Read the diagram left to right to match the installed photo from top to bottom. The example uses COM4 and COM3 for the vertical motor and COM2 and COM1 for the horizontal motor. If the individual directions differ, follow the commands you recorded above. A and B simply name the two wires on each motor.

![Example motor wiring with vertical motor on COM4 and COM3, horizontal motor on COM2 and COM1, fused positive on all NO contacts and negative on all NC contacts](motor-relay-wiring.svg)

[Open the full-size wiring diagram](motor-relay-wiring.svg). K4 through K1 are the relay channels. The D numbers identify the Uno control pins.

| Relay | Command and Uno pin | NO (normally open) | COM (common) | NC (normally closed) |
| --- | --- | --- | --- | --- |
| 4 | Down `d` · D3 | Fused motor + | COM4 → vertical motor B | Motor supply − |
| 3 | Up `u` · D2 | Fused motor + | COM3 → vertical motor A | Motor supply − |
| 2 | Right `r` · D7 | Fused motor + | COM2 → horizontal motor B | Motor supply − |
| 1 | Left `l` · D4 | Fused motor + | COM1 → horizontal motor A | Motor supply − |

For two motors sharing one supply, distribute fused positive to all four NO terminals and negative to all four NC terminals. **Keep the four COM terminals separate.** Use the supply voltage specified for the motors. The 12 V coil marking alone does not establish the motor voltage.

#### How direction changes

With both relays off, each COM connects to NC. Both motor leads sit at supply negative, so there is no voltage across the motor. In the horizontal example, a left command energizes relay 1 and switches lead A to positive while B stays negative. A right command energizes relay 2 instead, making B positive and A negative. The vertical pair works the same way.

For the first powered test, start away from the travel limits, confirm both axes show `manual/stopped`, then enable motor power and **tap** one direction at a time. If an axis moves backward, disconnect all power and swap only that motor's two COM leads. Keep the limit switch assignments unchanged. Verify each command moves toward its matching limit before resuming automatic tracking.

## Joystick pushbutton and LCD menu

The tracker uses the center click on the [pictured joystick](trackingandmenubutton.jpg). Press the stick straight down. Tilting it has no effect because A0–A3 read the light sensors and A4–A5 drive the LCD.

| Module label | Wire in photo | Uno connection |
| --- | --- | --- |
| GND | Gray | GND |
| +5V | Purple | 5V |
| VRy | Blue | Leave disconnected |
| VRx | Green | Leave disconnected |
| SW | Yellow | D12 |

Follow the printed labels if your wire colors differ. D12 uses the internal pull-up and expects SW to connect to GND when pressed. The sketch filters switch bounce for 30 ms. The button is optional.

1. **Press once to stop both axes.** The LCD shows `Paused: tap menu`. Release the button. Holding this first press cannot restart the motors.
2. **Tap to change pages.** Cycle through the four light readings, limit states and pause instructions. On the limits page, `X` means blocked and `-` means closed. L, R, U and D correspond to left, right, up and down.
3. **Hold again for at least 1.5 seconds and release** on any menu page to resume automatic tracking on both axes.

While paused, serial reports show `menu`. USB and Bluetooth jog and resume commands are ignored. Send `s` or Space to close the menu with both axes stopped in manual mode. Resetting the Uno restores automatic tracking.

Test with motor power disconnected. Check that the first click changes both axes to manual, each limit switch changes its own indicator, and a separate long press restores both axes to automatic. The button also works without the LCD.

## Manual control

Use PuTTY or a Bluetooth serial terminal at 9600 baud. Send lowercase keys immediately without Enter. If the joystick menu is open, press Space to exit first.

**Select the mechanism before jogging.** Each selection stops both DC axes and cancels automatic tracking. The serial report shows `Jog=servo` or `Jog=DC` and the commanded servo angles. Reset restores DC selection and automatic tracking.

| Key | Action |
| --- | --- |
| `j` | Select the sensor servos and show angles on the LCD |
| `m` | Select the DC geared motors and hold the current servo angles |
| Left / right arrows or `l` / `r` | Jog the selected mechanism horizontally |
| Up / down arrows or `u` / `d` | Jog the selected mechanism vertically |
| `c` | Stop DC motion and center both servos at 90° without changing the selection |
| Space or `s` | Stop DC motion and hold the last commanded servo angles |
| `x` / `v` | Select DC and resume horizontal / vertical tracking respectively |
| `help` | Print the README over serial |

**Servo test:** With motor power disconnected and the linkage clear, press `j`, then `l` and `u`. Expect `Servo H=91 V=91`. Press `c` to center, then `m` for DC control. Each key event changes the requested angle by 1°. Holding a key repeats steps. Left and up increase the angles. Right and down decrease them. The calibration sketch allows 0–180° horizontally and 90–180° vertically, so down has no effect at startup. Verify physical clearance before using the full range. The four limit switches protect the DC axes only.

Resuming tracking from the terminal or joystick recenters both servos. Automatic corrections wait one second after a centering command, including at startup.

**DC jogging:** Tap an arrow for a 100 ms pulse. During the first five seconds, the sketch waits 650 ms between pulses. After that, the pause drops to 150 ms and holding an arrow can sustain motion if the terminal repeats the key. Sustained motion ends 220 ms after the last repeat or when the corresponding limit opens.

## Optional HC-05 Bluetooth control

Use an HC-05 Bluetooth Classic serial (SPP) breakout configured for **9600 baud** in data mode. The Sensor Shield V5.0 Bluetooth header shares the hardware serial port with USB. Disconnect the module for uploads and USB terminal control. Use one command source at a time.

With power disconnected, wire the module as follows.

| HC-05 | Arduino Uno |
| --- | --- |
| VCC | 5V only for a breakout rated for 5 V input |
| GND | GND |
| TXD | D0 (Uno RX) |
| RXD | D1 (Uno TX) through the divider below |

Connect D1 through a 1 kΩ resistor to RXD, then connect a 2 kΩ resistor from RXD to GND. This reduces the Uno's 5 V signal to about 3.3 V.

Pair the module with an Android phone or computer using the module's pairing PIN. Connect from a Bluetooth Classic serial terminal. Set up buttons to send single lowercase characters without line endings.

| Send | Action |
| --- | --- |
| `j`, `m`, `c` | Select servos, select DC motors or center servos |
| `l`, `r`, `u`, `d` | Jog the selected mechanism left, right, up or down |
| `s` | Stop both axes and switch both to manual |
| `x`, `v` | Resume horizontal or vertical tracking |
| `help` | Print the README over Bluetooth |
| `?` | Request the next status report early |

The shared serial port streams status about twice a second and accepts the same commands over USB or Bluetooth.

For a first test with motor power disconnected, send `s`, then `m`, then `?`. Check that both axes show `manual/stopped`. Test each jog button against the relay table. Disconnecting Bluetooth leaves the selected modes in effect. A repeated jog times out when commands stop arriving. Keep a physical motor power cutoff accessible.

## Reading the tracker

The serial report updates about twice per second. It includes the four sensor readings, tracking mode, motor direction and limit states.

- `dH` is the left average minus the right average. Positive values request left movement.
- `dV` is the top average minus the bottom average. Positive values request upward movement.
- Automatic movement requires the absolute difference to exceed `tol`. The sketch adjusts tolerance for average readings from 1 to 299 and uses 50 otherwise.

If manual directions and limits are correct but an axis tracks away from the light, change the fifth value (`reverseTracking`) in that axis's initializer from `false` to `true` and upload again. This preserves the relay and limit assignments.

## 1602 I²C LCD wiring

The display is optional. Connect a 5 V 16×2 LCD with a PCF8574 or PCF8574A I²C backpack.

| LCD backpack pin | Arduino Uno pin |
| --- | --- |
| VCC | 5V |
| GND | GND |
| SDA | A4 (SDA) |
| SCL | A5 (SCL) |

The four light sensors use A0–A3. The sketch uses the Arduino `Wire` library and checks for the display at `0x27` and `0x3F`.

The first row shows average light and tracking tolerance. The second row shows the signed light differences for the horizontal and vertical axes, followed by each axis’s mode (`A` for automatic and `M` for manual, horizontal first).
