# Week 1 – System Setup and Environment Verification

[← Project 5 Main Page](../project5.md)

## 1. Introduction

We started with a simple check. Could we upload a program to the ESP32, see it run and communicate with it over USB? Testing these functions first gave us a way to isolate programming problems before connecting the audio interfaces.

## 2. Design Summary

### Development environment

1. We installed the Arduino IDE, the ESP32 board support package and the USB serial driver.
2. We connected the ESP32 DevKit V1 by USB and selected the ESP32 Dev Module board profile and the corresponding serial port.
3. We uploaded a blink sketch and checked serial communication. We also prepared the ESP32 I²S driver for the next stage.

![Setup sequence from the Arduino IDE through USB upload to the ESP32 and LED and serial checks](../../assets/project5/setup.png)

*Setup sequence reconstructed from our Week 1 procedure.*

### LED verification

The sketch configured the onboard LED pin as an output in `setup()`. In `loop()`, it alternated the pin between high and low, with a delay after each change. A repeating blink let us distinguish a running sketch from a power indicator that stays on.

This pseudocode summarizes the check.

```text
setup
    configure the onboard LED pin as an output

loop
    set the LED pin HIGH
    wait
    set the LED pin LOW
    wait
    repeat
```

The [later audio sketch](../../code/project5/LiveHarmony/LiveHarmony.ino#L498-L544) shows how we extended the setup to initialize the serial port and both I²S drivers.

## 3. Testing and Results

| Check | Observation | Result |
|---|---|:---:|
| Compile and upload | The Arduino IDE completed the upload to the ESP32. | Passed |
| Program execution | The onboard LED blinked repeatedly. | Passed |
| USB serial connection | We established serial communication with the board. | Passed |

### Hardware assembly

We soldered the module connections, assembled the breadboard and identified the clock, word-select and data pins for both audio interfaces. The [final working circuit photo](../project5.md#final-working-circuit) shows how the modules were arranged once the audio system was complete. We recorded the Week 1 LED and serial checks in the table above.

## 4. Challenges and Solutions

A successful upload alone could not tell us whether the program kept running. The blinking LED gave us a visible check of the main loop, and the serial check verified the connection we would use to inspect microphone samples. We left audio verification for Week 2.

## 5. Individual Contributions

- **Gian Lau** led the blink and setup programming and worked with Amy on [assembly and board verification](#3-testing-and-results).
- **Amy Copegog** documented the [environment setup](#2-design-summary) and test results and worked with Gian on soldering, assembly and testing.

## 6. Next Steps

Configure I²S reception and transmission, check the microphone signal in Serial Plotter and play the captured speech through the speaker.

[Continue to Week 2 →](week2.md)
