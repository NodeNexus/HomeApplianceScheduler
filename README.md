# Appliance scheduler

A weekly timer for two appliances that keeps its plan through power cuts and never needs the internet.

**[Try it in your browser](https://nodenexus.github.io/HomeApplianceScheduler/)**

[![Appliance scheduler, shown in its browser demo](https://nodenexus.github.io/HomeApplianceScheduler/preview.png)](https://nodenexus.github.io/HomeApplianceScheduler/)

## What it does

- One on and off time per appliance for each day of the week.
- Handles periods that run past midnight, such as 22:00 to 06:00.
- Keeps time with a battery-backed DS3231, and stores the plan in flash.
- Leaves both relays off if the clock is missing or was never set.
- Sets the clock from your phone with one button.

## Parts

- ESP32 dev board
- DS3231 clock module with a coin cell
- 2-channel relay board

## Wiring

| Part | Pin | Board |
|---|---|---|
| DS3231 | SDA | GPIO21 |
| DS3231 | SCL | GPIO22 |
| Relay 1 | IN | GPIO19 |
| Relay 2 | IN | GPIO18 |

DS3231 to 3.3 V, relay board to 5 V, all grounds together.

## Build it

1. Open `HomeApplianceScheduler.ino` in the Arduino IDE and change `AP_PASSWORD` near the top (8 characters or more).
2. Choose the board **ESP32 Dev Module** and upload.
3. Join the Wi-Fi network `Scheduler-ESP32` with your phone and open <http://192.168.4.1>.
4. Press **Set the clock from this phone** once, then add your times.

Libraries, from the Arduino Library Manager: ESP Async WebServer 3.12.1, Async TCP 3.6.1, ArduinoJson 7.4.3, RTClib 2.1.4.

## Settings

At the top of `HomeApplianceScheduler.ino`:

| Setting | Default | What it does |
|---|---|---|
| `RELAY_ON` | HIGH | Use `LOW` for relay boards that switch on a low signal. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- One period per appliance per day.
- Relays that switch mains voltage need an enclosure, a fuse and someone who knows mains wiring.

## Licence

[MIT](LICENSE)
