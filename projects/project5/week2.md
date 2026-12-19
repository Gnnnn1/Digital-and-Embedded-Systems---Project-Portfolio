# Week 2 – Audio Interface Development

[← Project 5 Main Page](../project5.md)

## 1. Introduction

We brought up the audio path in two stages. First we checked whether the INMP441 responded to speech and clapping. Then we sent the captured samples to the MAX98357A and listened to the speaker. This gave us a reference for the filtering tests in Week 3.

## 2. Design Summary

### I²S wiring

![INMP441 connected to ESP32 GPIO 26, 27 and 33. MAX98357A connected to GPIO 14, 15 and 22. Both modules share ground.](../../assets/project5/wiring.png)

| Signal | INMP441 · I²S0 receive | MAX98357A · I²S1 transmit |
|---|---|---|
| Bit clock | GPIO26 → SCK | GPIO14 → BCLK |
| Word select | GPIO27 → WS | GPIO15 → LRC |
| Audio data | SD → GPIO33 | GPIO22 → DIN |

The ESP32 supplies the clocks on both ports. Audio data flows into GPIO33 and out of GPIO22. We grounded the microphone’s L/R pin to select the left slot. The amplifier drives a single speaker.

### Sample format and timing

Each frame contains two 32-bit slots. The microphone supplies a 24-bit sample in its selected slot. We kept the two-slot I²S format and extracted one mono sample per frame.

| Parameter | Value |
|---|---:|
| Sample rate and word-select frequency | 16 kHz |
| Bits per frame | 2 × 32 = 64 bits |
| Calculated bit clock | 16,000 × 64 = 1.024 MHz |
| Time per frame | 62.5 µs |

![Simplified I²S timing showing the bit clock, word select and data during the left and right channel slots.](../../assets/project5/i2s-timing.png)

*The timing diagram illustrates channel selection. It shows a shortened data word for readability.*

### Audio transfer

We used the ESP32 I²S driver in `driver/i2s.h`. Direct memory access (DMA) transferred blocks between the peripherals and memory while the CPU handled the samples.

1. `i2s_driver_install()` and `i2s_set_pin()` configured each port and its GPIO assignments.
2. `i2s_read()` filled the input buffer. We selected the microphone slot from each pair of words.
3. We placed the mono signal in both output slots and used `i2s_write()` to send the block to the amplifier.

The [live prototype’s I²S setup and processing loop](../../code/project5/LiveHarmony/LiveHarmony.ino#L498-L620) show this interface with the later processing stages added.

## 3. Testing and Results

| Test | What we observed | What it verified |
|---|---|---|
| Speak near the microphone | The amplitude changed with speech in Arduino Serial Plotter. | The receiver was capturing a changing signal. |
| Clap near the microphone | The plot showed a sharp peak. | The input responded to a short transient. |
| Listen through the speaker | We heard our speech without major distortion. | The microphone and amplifier worked together. |
| Continue speaking | Playback continued without major interruptions. | The transfer loop kept up during the test. |

The [assembled prototype](../../assets/project5/prototype.jpg) shows the physical separation between the speaker and microphone. The [final demonstration](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4) shows the same hardware operating with harmony processing.

## 4. Challenges and Solutions

During an early speaker test, the serial monitor showed 440 Hz test mode but we heard no tone. That message only confirmed which program branch was running. We checked the input separately with Serial Plotter and verified the complete path by listening to speech. The later playback test succeeded. We did not isolate a single cause for the earlier silence.

We also moved the speaker away from the microphone to reduce acoustic feedback during continuous playback.

## 5. Individual Contributions

- **Gian Lau** led the [I²S programming](../../code/project5/LiveHarmony/LiveHarmony.ino#L498-L570) and worked with Amy to wire the modules and test capture and playback.
- **Amy Copegog** documented the [pin assignments](#2-design-summary) and [listening tests](#3-testing-and-results) and shared the wiring and testing with Gian.

## 6. Next Steps

Keep the sample rate at 16 kHz, compare the unfiltered signal with several moving-average lengths and check whether filtering finishes within one audio block.

[← Week 1](week1.md) · [Continue to Week 3 →](week3.md)
