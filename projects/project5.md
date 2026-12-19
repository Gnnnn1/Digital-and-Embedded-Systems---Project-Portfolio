# Project 5 – Embedded Systems – Audio Project

**Application** — Digital audio filtering and vocal harmonization  
**Group members** — Amy Copegog & Gian Lau  
**Microcontroller** — ESP32 DevKit V1

## Project Overview

We built a real-time vocal harmonizer that plays the original voice and two harmonies together through one speaker. As the singer changes notes, the ESP32 tracks the melody and generates a musical third above it and a third below it. The original voice stays audible throughout.

[Watch the hardware demonstration (MP4, 39 seconds)](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4) · [Final circuit](#final-working-circuit) · [Wiring guide](../assets/project5/wiring.png) · [Schematic](../assets/project5/schematic.png)

## System Design

- **Main hardware** — An INMP441 digital microphone feeds the ESP32. A MAX98357A I²S amplifier drives one speaker. We assembled the modules on a breadboard with jumper wires and powered the ESP32 over USB.
- **Audio data flow** — The ESP32 receives mono audio at 16 kHz. It uses a 4 kHz copy to estimate pitch and musical key. Two pitch shifters use those estimates to generate the upper and lower voices.
- **Live mix** — The mixer adds the two shifted voices to the original sample, limits the result and sends the same mix to both I²S output slots.

![The microphone feeds the lead and two pitch shifters in parallel. All three signals meet at one mixer before the amplifier and speaker.](../assets/project5/system.png)

*Solid lines show audio paths. Dashed lines show how pitch and key estimation guide both harmonies.*

## Weekly Development

| Week | Milestone | Documentation |
|:---:|---|---|
| 1 | System Design and Environment Setup | [Week 1](project5/week1.md) |
| 2 | Audio Interface Development | [Week 2](project5/week2.md) |
| 3 | Audio Sampling and Basic DSP | [Week 3](project5/week3.md) |
| 4 | Application Development | [Week 4](project5/week4.md) |
| 5 & 6 | Integration and Testing | [Final system and results](#final-system-and-results) |

## Final System and Results

We first verified continuous microphone-to-speaker playback and compared four moving-average filter lengths. We then added the two harmony voices to the live signal. During the demonstration, we could hear the original melody and the harmonies at the same time.

| Test | Result | Evidence |
|---|---|---|
| Audio capture and output | Speech changed the input amplitude, claps produced sharp peaks, and speech played continuously through the speaker. | [Interface tests](project5/week2.md#3-testing-and-results) |
| Live filtering | Four samples gave the best balance of smoothing and speech clarity. Sixteen samples made speech sound muffled. | [Serial Plotter captures](project5/week3.md#measured-waveforms) |
| Vocal harmony | The lead remained audible while the higher and lower voices followed the melody in the same speaker output. | [Listening guide](project5/week4.md#3-testing-and-results) |

### Final working circuit

<a href="../assets/project5/final-circuit.webp"><img src="../assets/project5/final-circuit.webp" width="310" alt="Final ESP32 harmonizer on a red work surface with a wired microphone, breadboard amplifier and round speaker"></a>

*Our completed prototype during testing.* The USB cable connects to the ESP32 at the upper left. The microphone sits off the breadboard at the upper right. Two leads run from the amplifier to the round speaker below. We kept the speaker away from the microphone to reduce feedback.

The [Week 2 wiring guide and schematic](project5/week2.md#2-design-summary) show the connections hidden by the jumper wires in this photograph.

**Limitations** — A melody with few distinct notes can make the key ambiguous. The video demonstrates the combined sound. Checking the tuning of each harmony would require a controlled input and a frequency measurement.

## Final Deliverables

- **Demonstration video** — [Vocal harmonizer on the breadboard](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4)
- **Source code** — [LiveHarmony Arduino sketch](../code/project5/LiveHarmony/LiveHarmony.ino) · [Mixing function](../code/project5/LiveHarmony/LiveHarmony.ino#L464-L478) · [Week 4 design](project5/week4.md#2-design-summary)
- **Hardware diagrams** — [System block diagram](../assets/project5/system.png), [point-to-point wiring](../assets/project5/wiring.png) and [module-level schematic](../assets/project5/schematic.png)
- **Supporting documentation and test results** — [Sampling and filter tests](project5/week3.md) and [harmony development and verification](project5/week4.md)
