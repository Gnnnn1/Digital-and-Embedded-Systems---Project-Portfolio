---
title: "Week 1 – System Design and Environment Setup"
course: "ELIC 329 – Digital and Embedded Systems"
project: "Real-Time Audio Processing Using ESP32"
week: 1
---

# Week 1 – System Design and Environment Setup

## 1. Introduction

The objective of the overall project is to develop a real-time digital audio processing system using an ESP32 microcontroller. The system captures sound through an INMP441 I²S digital microphone, processes the audio, and sends the result to a MAX98357A I²S amplifier and speaker.

The selected application is a real-time audio filtering system. A moving average filter is planned to reduce noise while retaining intelligible speech.

The Week 1 goals were to select the audio application, identify the required digital signal-processing functions and hardware, establish the development environment, and verify that the ESP32 could be programmed.

## 2. Design

### 2.1 Selected application and required functions

The selected application is real-time audio filtering. The planned system functions include:

- Audio sampling from the INMP441 microphone.
- Digital filtering using a moving average filter.
- Audio playback through the speaker.
- Buffer management for audio samples.
- Timing analysis.
- Gain or volume scaling.
- Real-time audio transfer to the MAX98357A amplifier.
- Pitch detection, pitch shifting, delay processing and signal mixing as identified project functions.

The Week 1 work focused on system planning and platform setup. The later processing functions are not reported as implemented during this week.

### 2.2 System block diagram

```text
        Sound
          |
          v
   +--------------+
   | INMP441      |
   | Microphone   |
   +--------------+
          | I²S input
          v
   +--------------+
   | ESP32        |
   | Audio DSP    |
   | Processing   |
   +--------------+
          | I²S output
          v
   +--------------+
   | MAX98357A    |
   | Amplifier    |
   +--------------+
          |
          v
       Speaker
```

The signal-flow diagram shows sound entering the microphone, audio samples travelling to the ESP32 over I²S, processing taking place on the ESP32, and the processed signal being sent to the amplifier and speaker.

### 2.3 Hardware components

| Component | Purpose |
|---|---|
| ESP32 DevKit V1 | Main microcontroller |
| INMP441 | Digital I²S microphone |
| MAX98357A | I²S Class-D audio amplifier |
| Speaker | Audio output device |
| USB cable | Programming and power |
| Breadboard and jumper wires | Hardware connections |

The components were received, soldered and tested, as recorded in the original report.

### 2.4 Hardware interfaces

**I²S microphone input**

| Signal | ESP32 GPIO |
|---|---:|
| BCLK | GPIO26 |
| WS | GPIO27 |
| SD | GPIO33 |

**I²S amplifier output**

| Signal | ESP32 GPIO |
|---|---:|
| BCLK | GPIO14 |
| LRC | GPIO15 |
| DIN | GPIO22 |

These are the pin assignments documented in the project report.

## 3. Code

### 3.1 Development environment

The following software and drivers were installed and configured:

- Arduino IDE.
- ESP32 Board Support Package.
- ESP32 I²S Driver Library.
- USB Serial Driver.

The ESP32 was connected to the development computer through USB. Code uploads and serial communication were successfully verified.

### 3.2 LED blink verification

A basic LED blink program was uploaded to check the microcontroller and development setup.

The original report does not include the source code listing or a repository link. Add the actual file link when the program is uploaded to the repository, for example:

- `[LED blink source code](../source/week1/led_blink.ino)` — add this file before using the link.

## 4. Simulation and Testing

No digital audio simulation or waveform analysis is documented for Week 1. The verification performed at this stage was a hardware and development-environment test.

**LED blink test results:**

- The program uploaded successfully.
- The on-board LED blinked repeatedly as expected.
- Serial communication was confirmed.

These results established that the ESP32 platform and programming environment were functioning.

## 5. Hardware Implementation

The project hardware was assembled using the ESP32 DevKit V1, INMP441 microphone, MAX98357A amplifier, speaker, breadboard and jumper wires. The components were received, soldered and tested.

The microphone and amplifier interface pins were identified and recorded for the planned I²S connections. The original report includes hardware-interface tables and a system signal-flow diagram.

**Evidence to include in the portfolio:** Add the original hardware photographs and connection photographs to `assets/week1/`, then link them here. The uploaded report identifies the components and connections but does not provide a detailed pin-by-pin wiring photograph in the extracted text.

## 6. Reflection

Week 1 established the foundation for the embedded audio project. Selecting the microphone-to-ESP32-to-amplifier architecture clarified how the audio signal would move through the system. Identifying the I²S signals and GPIO assignments was important for planning communication between the digital microphone, microcontroller and amplifier.

The LED blink test was a useful first verification step. It confirmed that the ESP32 could be programmed and communicate over USB before more complex audio functions were attempted.

The work also introduced the importance of separating a project into hardware interfaces, software configuration and signal-processing tasks. This preparation supports the later implementation of sampling, buffering and digital filtering.

## 7. Week 1 Progress Summary

- Selected real-time audio filtering as the project application.
- Identified the main DSP functions.
- Identified and tested the project components.
- Documented I²S input and output GPIO assignments.
- Installed and configured the Arduino and ESP32 development tools.
- Successfully uploaded and tested an LED blink program.

**Next step:** Configure I²S audio acquisition and output, then verify that microphone samples can be captured and played through the speaker.
