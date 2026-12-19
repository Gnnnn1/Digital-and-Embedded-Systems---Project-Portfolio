# Week 4 – Application Development

[← Project 5 Main Page](../project5.md)

## 1. Introduction

We turned our microphone-to-speaker system into a **real-time vocal harmonizer**. The ESP32 keeps the original voice in the mix and adds two pitch-shifted voices. As the melody changes, the listener hears the lead and its harmonies together through one speaker.

[Watch the demonstration (MP4, 39 seconds)](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4) · [View the system diagram](../../assets/project5/system.png)

## 2. Design Summary

### How the three voices play together

We kept the microphone signal at its original pitch and sent a copy to the pitch shifter. The ESP32 generates one voice a third above the melody and another a third below it. The mixer combines all three for each output sample.

![Illustrative upper, original and lower waveforms aligned in time above their combined speaker output](../../assets/project5/playback.png)

*Example in C major.* When the singer holds C4, the speaker carries C4, E4 and A3 together. The illustration uses sine waves to show how the three signals overlap.

### Mixing in the Arduino sketch

The [mixHarmony function](../../code/project5/LiveHarmony/LiveHarmony.ino#L464-L478) starts with the original sample and adds both shifted samples before returning the result.

```cpp
float out = static_cast<float>(lead);
out += shiftVoice(0, harmonySweep, invSweep);
out += shiftVoice(1, harmonySweep, invSweep);
```

| Voice | Pitch | Target gain in the sketch |
|---|---|---:|
| Original | Unshifted | 1.00 |
| Upper harmony | Two scale steps up | 0.60 |
| Lower harmony | Two scale steps down | 0.40 |

Each gain scales one signal before addition. The coefficients do not represent percentages of the final output. The [output loop](../../code/project5/LiveHarmony/LiveHarmony.ino#L570-L598) limits the combined sample to the signed 24-bit range and places it in both I²S slots.

### Continuous audio processing

| Setting | Value in the live sketch |
|---|---|
| Audio sample rate | 16,000 frames per second |
| Block duration | 128 frames ÷ 16,000 = 8 ms |
| I²S buffer per direction | 128 frames × 2 slots × 4 bytes = 1,024 bytes |
| DMA buffers | Three for input and two for output |
| Moving average | Four samples, bypassed by default |
| Pitch updates | Every two blocks, or 16 ms |

The ESP32 processes a new block every 8 ms. This interval describes the audio block size. The total delay through the buffers and pitch shifter was not measured.

### Pitch and key detection

The [pitch detector](../../code/project5/LiveHarmony/LiveHarmony.ino#L107-L180) averages groups of four microphone samples to produce a 4 kHz analysis signal. It compares repeating patterns, estimates the period and converts the resulting frequency to a MIDI note. The audio sent to the mixer stays at 16 kHz.

The [key estimator](../../code/project5/LiveHarmony/LiveHarmony.ino#L182-L310) tracks recent notes and compares their distribution with major and minor key profiles. The included sketch starts in E major and switches when it has enough evidence to confirm another key.

### Choosing a musical third

The program maps a note to the active major or natural-minor scale, then moves two scale positions up or down. Counting the starting note as one makes this a musical third. The number of semitones changes with the note.

| Input in C major | Upper third | Lower third |
|---|---|---|
| C4 | E4 · +4 semitones | A3 · −3 semitones |
| D4 | F4 · +3 semitones | B3 · −3 semitones |
| E4 | G4 · +3 semitones | C4 · −4 semitones |

The pitch ratio is $r = 2^{\Delta s/12}$, where $\Delta s$ is the semitone change. For C4, the upper ratio is about **1.260** and the lower ratio is about **0.841**. These examples show the intended targets for a known key.

### Generating both harmony voices

The [scale calculation](../../code/project5/LiveHarmony/LiveHarmony.ino#L314-L342) sets the interval for each voice. Both pitch shifters read from a shared circular buffer. Within each voice, the [pitch shifter](../../code/project5/LiveHarmony/LiveHarmony.ino#L437-L462) crossfades between two read positions so one can reset while the other remains audible.

Each voice starts at a pitch ratio of 1.0 and a mix level of zero. When the detector finds a usable note, the ratio and level move gradually toward their targets. The original voice remains in the output as the harmonies fade in or out.

## 3. Testing and Results

[View the final circuit photograph](../project5.md#final-working-circuit) · [Open the hardware demo with sound](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4)

### Listening guide

A phone supplies the vocal melody near the microphone. Listen for the original vocal line in the speaker output and the higher and lower pitches sounding with it. The harmonies follow the same words and rhythm as the lead.

We heard the original and harmonized parts together. The [Arduino mixer](../../code/project5/LiveHarmony/LiveHarmony.ino#L464-L478) shows how the ESP32 creates that combined signal. The video also captures the phone and narration in the room, so it cannot establish the exact gain or tuning of each voice.

## 4. Challenges and Solutions

| Challenge | Approach and remaining limitation |
|---|---|
| A melody with few distinct notes can fit several keys. | The program starts with a fallback key and waits for repeated evidence before changing it. |
| Consonants and silence can interrupt pitch tracking. | The [control logic](../../code/project5/LiveHarmony/LiveHarmony.ino#L388-L398) briefly holds the last interval. After three missed checks it fades both harmonies down while keeping the lead in the mix. |
| A changing delay can introduce clicks or alter vocal tone. | Crossfading and smoothing reduce abrupt changes. Fast transitions can still sound less natural. |

## 5. Individual Contributions

- **Gian Lau** led the [pitch and harmony programming](../../code/project5/LiveHarmony/LiveHarmony.ino#L314-L481) and worked with Amy on the hardware and playback tests.
- **Amy Copegog** documented the [processing sequence](#2-design-summary) and [demonstration results](#3-testing-and-results) and shared hardware integration and testing with Gian.

## 6. Next Steps

For a quantitative test, set the key to C major and feed in a steady C4 tone at 261.63 Hz. Check the spectrum of the **combined output** for peaks near 220.00 Hz (A3), 261.63 Hz (C4) and 329.63 Hz (E4) during the same time window. These are calculated targets. A separate test with changing notes would show how quickly the harmonies follow the melody.

[← Week 3](week3.md) · [Final system and results →](../project5.md#final-system-and-results)
