# Project 5 – Embedded Systems – Audio Project

**Application** — Digital audio filtering and vocal harmonization  
**Group members** — Amy Copegog & Gian Lau  
**Microcontroller** — ESP32 DevKit V1

## Project Overview

We built a vocal harmonizer that records a two-second phrase and plays it back three times. First we hear the original, then a harmony a musical third above it, then a third below it. Replaying the same phrase lets us compare the pitch changes without asking a singer to repeat the performance.

[Watch the hardware demonstration (MP4, 39 seconds)](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4) · [View the assembled prototype](../assets/project5/prototype.jpg)

## System Design

- **Main hardware** — An INMP441 digital microphone feeds the ESP32. A MAX98357A I²S amplifier drives one speaker. We assembled the modules on a breadboard with jumper wires and powered the ESP32 over USB.
- **Audio data flow** — The ESP32 captures one microphone channel at 16 kHz. It uses a 4 kHz copy to estimate pitch and key, then applies the chosen intervals to the 16 kHz recording. The original and both harmonies use the same output path.
- **System block diagram** — The two branches below show how the ESP32 uses the recording for both analysis and playback.

![The ESP32 stores a two-second recording, estimates pitch and key, and sends the original and two shifted passes to the amplifier and speaker.](../assets/project5/system.png)

## Weekly Development

| Week | Milestone | Documentation |
|:---:|---|---|
| 1 | System Design and Environment Setup | [Week 1](project5/week1.md) |
| 2 | Audio Interface Development | [Week 2](project5/week2.md) |
| 3 | Audio Sampling and Basic DSP | [Week 3](project5/week3.md) |
| 4 | Application Development | [Week 4](project5/week4.md) |
| 5 & 6 | Integration and Testing | [Final system and results](#final-system-and-results) |

## Final System and Results

We first tested continuous microphone-to-speaker playback. We then added a moving-average filter and compared four filter lengths. For the final demonstration we used separate playback passes so that each harmony could be heard on its own.

| Test | Result | Evidence |
|---|---|---|
| Audio capture and output | Speech changed the input amplitude, claps produced sharp peaks, and speech played continuously through the speaker. | [Interface tests](project5/week2.md#3-testing-and-results) |
| Live filtering | Four samples gave the best balance of smoothing and speech clarity. Sixteen samples made speech sound muffled. | [Serial Plotter captures](project5/week3.md#measured-waveforms) |
| Vocal harmony | The same short phrase can be heard at different pitches. The final program plays the original, upper and lower parts in sequence. | [Listening guide](project5/week4.md#3-testing-and-results) |

**Limitations** — A short phrase may contain too few different notes to establish a key. The detector can also carry the previous note through a consonant. The video demonstrates an audible pitch change. Measuring tuning accuracy would require a known input and a frequency measurement for each output.

## Final Deliverables

- **Demonstration video** — [Vocal harmonizer on the breadboard](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4)
- **Source code** — [Earlier live-mixing sketch](../code/project5/LiveHarmony/LiveHarmony.ino) and [final playback algorithm](project5/week4.md#2-design-summary). The sketch mixes voices continuously. The final recorded-playback sketch is documented separately and its source file is unavailable here.
- **Hardware diagrams** — [System block diagram](../assets/project5/system.png) and [GPIO wiring](../assets/project5/wiring.png)
- **Supporting documentation and test results** — [Sampling and filter tests](project5/week3.md) and [harmony development and verification](project5/week4.md)
