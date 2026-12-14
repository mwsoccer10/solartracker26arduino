# Arduino Solar Tracker

An Arduino Uno compares four light sensors and drives two motors through relay pairs to aim a panel left, right, up or down. Each axis can track automatically or be controlled from a USB serial terminal.

## Upload and first power-up

1. Leave motor power disconnected while checking the wiring and relay directions. **Both axes start in automatic mode on every reset**, including after an upload.
2. Open [Solar_Tracking.ino](Solar_Tracking/Solar_Tracking.ino) in the Arduino IDE. The separate servo calibration sketch is for centering hobby servos.
3. Select **Arduino Uno** and the board's USB port. Close any serial terminal using that port and click **Upload**. The tracker uses the included `Wire` library.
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
| Right | D5 | D9 |
| Up | D2 | D10 |
| Down | D3 | D11 |

Keep D0 and D1 free for USB serial. The sketch assumes active-low relay inputs. For an active-high module, change `relayOn` to `HIGH` before uploading.

Each motor uses two SPDT relays. Connect one motor lead to each COM terminal, both NC terminals to motor supply negative and both NO terminals to fused motor supply positive.

Wire each limit switch between its input and GND using COM and NC. The input uses an internal pull-up. Press each switch and confirm that only its direction changes from `closed` to `open/blocked` in the serial report. A disconnected switch wire also blocks that direction.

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

Use a terminal that sends keystrokes immediately and supports ANSI arrow keys.

| Key | Action |
| --- | --- |
| Left or right arrow | Switch horizontal tracking to manual and jog left or right |
| Up or down arrow | Switch vertical tracking to manual and jog up or down |
| Space | Stop both axes and leave both in manual mode |
| `h` | Resume horizontal tracking |
| `v` | Resume vertical tracking |

Tap an arrow for a 100 ms pulse. During the first five seconds, the sketch waits 650 ms between pulses. After that, the pause drops to 150 ms and holding an arrow can sustain motion if the terminal repeats the key. Sustained motion ends 220 ms after the last repeat or when the corresponding limit opens.

## Optional HC-05 Bluetooth control

Use an HC-05 Bluetooth Classic serial (SPP) breakout configured for **9600 baud** in data mode. The Uno sketch uses the AVR core's `SoftwareSerial` library. USB controls still work with the module unplugged.

With power disconnected, wire the module as follows.

| HC-05 | Arduino Uno |
| --- | --- |
| VCC | 5V only for a breakout rated for 5 V input |
| GND | GND |
| TXD | D6 (software RX) |
| RXD | D7 (software TX) through the divider below |

Connect D7 through a 1 kΩ resistor to RXD, then connect a 2 kΩ resistor from RXD to GND. This reduces the Uno's 5 V signal to about 3.3 V.

Pair the module with an Android phone or computer using the module's pairing PIN. Connect from a Bluetooth Classic serial terminal. Set up buttons to send single lowercase characters without line endings.

| Send | Action |
| --- | --- |
| `l`, `r`, `u`, `d` | Jog left, right, up or down |
| `s` | Stop both axes and switch both to manual |
| `h`, `v` | Resume automatic tracking for the selected axis |
| `?` | Request one Bluetooth status report |

Both ports accept movement commands. USB streams reports continuously. Bluetooth sends the next requested snapshot only while both motors are idle, so a report can pause during motion. Wait for the report to finish before sending another command because software serial can miss input while transmitting.

For a first test with motor power disconnected, send `s`, then `?`. Check that both axes show `manual/stopped`. Test each jog button against the relay table. Disconnecting Bluetooth leaves the selected modes in effect. A repeated jog times out when commands stop arriving. Keep a physical motor power cutoff accessible.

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
