# Week 4 – Application Development

[← Project 5 Main Page](../project5.md)

## 1. Introduction

We extended the ESP32 audio path into a vocal harmonizer. Our goal was to hear how the same phrase would sound a musical third above and below the original melody. We used a two-second recording so the words, rhythm and timing stayed the same for all three passes.

[Watch the demonstration (MP4, 39 seconds)](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4) · [View the system diagram](../../assets/project5/system.png)

## 2. Design Summary

### Recording and playback

The final program captures the selected microphone channel into `recordedAudio`, analyzes the clip, then reads the same buffer for each playback pass. The ESP32 sends the mono output to both I²S slots.

| Setting | Value | Design consequence |
|---|---|---|
| Recording | 16 kHz for 2 seconds | 32,000 mono samples |
| Storage | Signed 16-bit samples | 64,000 bytes (62.5 KiB) for the clip |
| I²S transfer | 128 frames × 2 slots × 4 bytes | 1,024 bytes per block per direction |
| DMA | Three receive buffers and three transmit buffers | Each 128-frame block spans 8 ms |
| Moving average | `FILTER_ENABLED = false` | The four-sample filter is bypassed |
| Level control | Harmony gain 0.80, output volume 0.40 | Each shifted pass has its own gain before output scaling |

The following pseudocode summarizes the final playback sequence.

```text
repeat
    record 2 seconds of mono audio
    analyze the recorded notes and select a key
    play the original recording
    wait 500 ms
    play the upper harmony alone
    wait 500 ms
    play the lower harmony alone
    wait 1,000 ms
```

### Pitch and key detection

1. **Find the period.** The ESP32 reduces the analysis rate to 4 kHz while retaining the original 16 kHz recording for playback. A 128-sample analysis window covers 32 ms. The detector advances by 256 original samples, or 16 ms, for up to 125 checks per clip.
2. **Identify a note.** The detector searches lags 6–54 for a local minimum in the normalized difference below 0.20. Parabolic interpolation refines that lag. The estimated frequency is $f_0 = 4000 / \text{lag}$, which gives the nearest MIDI note using $m = \mathrm{round}(69 + 12\log_2(f_0/440))$.
3. **Choose the key.** Valid notes contribute to 12 pitch-class counts that gradually decay. The program compares those counts with 24 major and minor profiles. It requires enough evidence, at least three represented pitch classes, a score of at least 0.55, a lead of at least 0.03 and repeated confirmation. Otherwise it uses C major. The serial output distinguishes `(estimated)` from `(fallback)`.

### Choosing a musical third

The program maps a note to the active major or natural-minor scale, then moves two scale positions up or down. Counting the starting note as one makes this a musical third. The number of semitones changes with the note.

| Input in C major | Upper third | Lower third |
|---|---|---|
| C4 | E4 · +4 semitones | A3 · −3 semitones |
| D4 | F4 · +3 semitones | B3 · −3 semitones |
| E4 | G4 · +3 semitones | C4 · −4 semitones |

The pitch ratio is $r = 2^{\Delta s/12}$, where $\Delta s$ is the semitone change. For C4, the upper ratio is about **1.260** and the lower ratio is about **0.841**. These examples show the intended targets for a known key.

### Generating the shifted voice

The pitch shifter reads from a circular audio buffer at two changing delay positions half a cycle apart. Linear interpolation supplies values between stored samples. A triangular crossfade blends the two reads so one can fade out while the other fades in. Smoothing the ratio and level reduces sudden changes as the target note moves.

A voice stores its position in `phase`. The initial `ratio` and `targetRatio` are both 1.0 for unchanged pitch. The initial `mix` and `targetMix` are both 0.0 so the shifted signal starts silent. The target values let the program move gradually toward a new pitch and level.

### Source code and version differences

The [live prototype](../../code/project5/LiveHarmony/LiveHarmony.ino) contains the [pitch detector](../../code/project5/LiveHarmony/LiveHarmony.ino#L107-L186), [scale-degree selection](../../code/project5/LiveHarmony/LiveHarmony.ino#L314-L345) and [delay-buffer pitch shifter](../../code/project5/LiveHarmony/LiveHarmony.ino#L419-L481). Its output settings differ from those of the recorded demonstration.

| Feature | Earlier live sketch | Final recorded version |
|---|---|---|
| Output | Lead plus upper and lower voices together | Original, upper and lower in separate passes |
| Fallback key | E major | C major |
| DMA buffers | 3 receive, 2 transmit | 3 receive, 3 transmit |

## 3. Testing and Results

[Open the hardware demo with sound](https://gnnnn1.github.io/Digital-and-Embedded-Systems---Project-Portfolio/assets/project5/demo.mp4)

| Approximate video time | What to listen or look for |
|---|---|
| 0:00–0:09 | A phone supplies a vocal phrase near the microphone. The breadboard and separate speaker are visible. |
| 0:09–0:18 | Listen for the short phrase repeating at different pitches. Compare the vowel sounds across repetitions. |
| 0:19–0:38 | The narration identifies the original signal and the upward and downward shifts. |

The pitch difference is audible. The recording also captures the phone and narration in the room, so it cannot establish the exact frequency of each speaker output or confirm the detected key. The continuous real-time test applies to the [earlier filtering stage](week3.md#3-testing-and-results). The final program deliberately waits for the recording and analysis before playback.

## 4. Challenges and Solutions

| Challenge | Approach and remaining limitation |
|---|---|
| A short phrase may fit several keys. | Confidence checks and a fallback keep playback possible. A fallback can still disagree with the song. |
| Silence and consonants may have no stable pitch. | Holding the last valid note and period prevents a sudden reset, but the previous harmony can carry into a transition. |
| A changing delay can introduce clicks or alter vocal tone. | Crossfading and smoothing reduce abrupt changes. Fast transitions can still sound less natural. |

## 5. Individual Contributions

- **Gian Lau** led the [pitch and harmony programming](../../code/project5/LiveHarmony/LiveHarmony.ino#L314-L481) and worked with Amy on the hardware and playback tests.
- **Amy Copegog** documented the [processing sequence](#2-design-summary) and [demonstration results](#3-testing-and-results) and shared hardware integration and testing with Gian.

## 6. Next Steps

For integration, we planned to clean up the sketch settings, record the three playback passes and bring the wiring, calculations and results together on the [main project page](../project5.md#final-system-and-results).

A useful follow-up test is to select C major, feed in C4 at 261.63 Hz and measure each isolated speaker output. The target frequencies are 329.63 Hz for E4 and 220.00 Hz for A3. A separate multi-note phrase and a saved serial log would let us check automatic key recognition independently.

[← Week 3](week3.md) · [Final system and results →](../project5.md#final-system-and-results)
