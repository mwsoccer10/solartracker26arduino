# Arduino Solar Tracker

Upload [Solar_Tracking.ino](Solar_Tracking/Solar_Tracking.ino) to the Arduino Uno.

## 1602 I²C LCD wiring

Connect a 5 V 16×2 LCD with a PCF8574 or PCF8574A I²C backpack.

| LCD backpack pin | Arduino Uno pin |
| --- | --- |
| VCC | 5V |
| GND | GND |
| SDA | A4 (SDA) |
| SCL | A5 (SCL) |

The four light sensors use A0–A3. The sketch uses the Arduino `Wire` library and checks for the display at `0x27` and `0x3F`.

The first row shows average light and tracking tolerance. The second row shows the signed light differences for the horizontal and vertical axes, followed by each axis’s mode (`A` for automatic and `M` for manual, horizontal first).
