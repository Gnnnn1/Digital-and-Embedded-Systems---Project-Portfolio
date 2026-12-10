# Week 2 – Audio Acquisition and Playback

**ELIC329 – Real-Time Vocal Harmony Generator Using ESP32**

## 1. Introduction

This mini project establishes the live audio path for an ESP32-based vocal harmony generator. An INMP441 microphone captures sound, the ESP32 stores the samples in a buffer, and a MAX98357A I²S amplifier drives a speaker.

The microphone input was first checked using Arduino Serial Plotter. The program was then expanded to include buffered audio output. After troubleshooting the wiring and testing the speaker output with a generated tone, live microphone-to-speaker playback was achieved: I could hear my voice through the speaker.

This stage implements unprocessed audio playback. Pitch shifting and vocal harmony generation will be added in later stages.

## 2. Hardware and Software

| Component / tool | Purpose |
|---|---|
| ESP32 development board | Audio acquisition, buffering, and output |
| INMP441 I²S microphone | Digital sound capture |
| MAX98357A I²S amplifier | Digital audio conversion and speaker drive |
| Speaker | Playback of the captured voice |
| Breadboard and jumper wires | Hardware interconnection |
| USB data cable | ESP32 programming and power |
| Arduino IDE | Development and uploading; initial setup used IDE 1.8.19 through Humber myApps |
| ESP32 by Espressif Systems, version 2.0.17 | Working board-support package |
| Serial Monitor / Serial Plotter | Startup messages and microphone sample visualization |

**Board selection:** ESP32 Dev Module  
**Included headers:** `Arduino.h`, `driver/i2s.h`, and `math.h` for the optional tone test. No additional audio library was required.

## 3. System Design

| INMP441 Microphone | → ESP32 → | MAX98357A Amplifier | → Speaker |
|---|---|---|---|
| Captures sound and sends I²S data | Receives, buffers, and transmits audio | Converts digital audio and amplifies it | Plays the captured voice |

**Input:** SCK → GPIO26, WS → GPIO27, SD → GPIO33.  
**Output:** BCLK → GPIO14, LRC → GPIO15, DIN → GPIO22.

The program uses **I²S port 0 for input** and **I²S port 1 for output**. Both are configured for 16 kHz audio with two 32-bit slots per frame. Each port generates its own BCLK and WS signals; the microphone and amplifier clocks are wired separately. All modules share ground.

The MAX98357A uses **I²S**, not I²C. Its `SD` pin controls shutdown/channel selection; audio data enters through `DIN`.

### Microphone connections

| INMP441 pin | ESP32 connection | Function |
|---|---|---|
| VDD | 3V3 | Microphone power |
| GND | GND | Ground reference |
| L/R | GND | Selects left-channel transmission |
| SCK / BCLK | D26 / GPIO26 | Input bit clock |
| WS | D27 / GPIO27 | Input word-select clock |
| SD / DOUT | D33 / GPIO33 | Microphone data output |

### Amplifier connections

The bottom header order is listed **left to right with the component side facing forward and the green speaker terminal at the top**.

| Position | MAX98357A pin | Connection |
|---|---|---|
| 1 | LRC / WS | ESP32 D15 / GPIO15 |
| 2 | BCLK | ESP32 D14 / GPIO14 |
| 3 | DIN | ESP32 D22 / GPIO22 |
| 4 | GAIN | Unconnected |
| 5 | SD / MODE | ESP32 3V3 |
| 6 | GND | ESP32 GND |
| 7 | VIN | ESP32 VIN in the USB-powered setup |

The amplifier supply voltage was not measured during this session because a multimeter was unavailable. VIN is intended to provide the amplifier's approximately 5 V supply in this arrangement; successful playback is a functional result, not a recorded voltage measurement.

The microphone's SD connects only to GPIO33. The amplifier's SD connects to 3V3 to enable it and select the left output channel. These two pins must not be joined.

### Speaker connections

| Green terminal | Connection |
|---|---|
| Left, marked − | Speaker negative wire |
| Right, marked + | Speaker positive wire |

The speaker wires are secured in the terminal block. Neither speaker terminal connects to GND. Power is disconnected before wiring changes.

## 4. Audio Acquisition and Buffering

The INMP441 produces signed 24-bit audio, received in 32-bit I²S slots. The working input configuration captures both slots so the active microphone signal can be identified as A or B in the diagnostic plot.

| Parameter | Configuration / calculation |
|---|---|
| Sampling frequency | 16,000 samples per second per channel |
| Slot width | 32 bits |
| Slots per frame | 2 |
| Calculated BCLK per port | 16,000 × 32 × 2 = 1.024 MHz |
| Frames per block | 256 |
| Input application buffer | 256 × 2 × 4 = 2,048 bytes |
| Output application buffer | 256 × 2 × 4 = 2,048 bytes |
| Total application audio arrays | 4,096 bytes, excluding DMA and driver memory |
| Audio duration per block | 256 / 16,000 = 16 ms |
| DMA configuration | 4 buffers of 256 frames per port |
| Serial baud rate | 115200 |

The clock frequency is calculated from the settings, not measured. The 16 ms block duration does not represent a measured end-to-end latency; DMA queues and other stages add delay.

The input code continuously transfers microphone samples into an array:

```cpp
int32_t audio[FRAME_COUNT * 2];
int32_t speakerAudio[FRAME_COUNT * 2];

i2s_read(MIC_PORT, audio, sizeof(audio),
         &bytesRead, pdMS_TO_TICKS(1000));
```

## 5. Program Operation

### I²S setup

The microphone uses `I2S_MODE_MASTER | I2S_MODE_RX`, while the amplifier output uses `I2S_MODE_MASTER | I2S_MODE_TX`. Both use `I2S_BITS_PER_SAMPLE_32BIT`, `I2S_CHANNEL_FMT_RIGHT_LEFT`, and standard I²S communication.

The program checks driver return values and prints an error if initialization or a transfer fails.

### Select and scale the microphone signal

`MIC_SLOT` selects A (`0`) or B (`1`) from the received buffer. The selected sample is multiplied by `VOLUME` and copied into both output slots:

```cpp
int32_t microphoneSample = audio[2 * i + MIC_SLOT];
int32_t outputSample =
    (int32_t)((double)microphoneSample * VOLUME);

speakerAudio[2 * i]     = outputSample;
speakerAudio[2 * i + 1] = outputSample;
```

Duplicating the signal makes the same voice available in either amplifier output channel. The exact final slot and volume should be retained in the saved working sketch; they were not separately recorded after playback was confirmed.

### Buffered output

`i2s_write()` sends the prepared samples to the amplifier. A loop handles partial writes until the complete block has been transferred. DMA supports continuous audio movement while the CPU prepares the next block.

### Diagnostic and playback modes

| Setting | Purpose |
|---|---|
| `TEST_TONE = true` | Sends a generated 440 Hz tone to check speaker output |
| `TEST_TONE = false` | Sends captured microphone audio to the speaker |
| `PRINT_SAMPLES = true` | Prints sparse individual A/B samples for diagnosis |
| `PRINT_SAMPLES = false` | Avoids ongoing serial output during normal playback |

The tone amplitude was increased from 1% to 5% of digital full scale during troubleshooting. Sound was subsequently heard, followed by successful voice playback. These percentages are digital sample amplitudes, not measured speaker power or sound levels.

## 6. Testing and Results

![Microphone input waveform](</code/audio(harmony)/i2s_microphone_waveform.png>)

*Figure 1. Microphone diagnostic output: A is blue and B is red. Values represent scaled signed audio samples.*

Channel A shows substantial positive and negative sample changes while B remains near zero in this capture. Positive and negative readings are normal for signed audio data. The microphone-only sketch was confirmed to respond to sound.

The plot consists of short snapshots separated by capture gaps. Joining them produces abrupt steps, so this screenshot is suitable for illustrating input activity but not for measuring pitch or waveform period.

### Playback results

| Test | Observation / result |
|---|---|
| ESP32 LED test | Successful programming and GPIO control |
| Microphone input test | Sound input received and displayed in Serial Plotter |
| Generated tone output | Audible output obtained during troubleshooting |
| Live microphone-to-speaker playback | Successful: my voice could be heard through the speaker |
| Measured supply voltages | Not recorded; multimeter unavailable |
| Quantitative latency, distortion, and frequency response | Not measured |

### Troubleshooting

| Problem | Action and finding |
|---|---|
| ESP32 compilation failures | Board package 2.0.17 provided a working development configuration |
| Initial microphone readings near zero | Wiring and raw samples were checked; the two-slot diagnostic revealed usable input |
| Fast-scrolling values | Display updates were limited separately from audio sampling |
| Constant high-pitched noise | Correcting the wiring stopped the squeal |
| Confusion between microphone SD and amplifier SD | Their separate data and enable functions were identified and wiring clarified |
| Silent output | Amplifier pin order, speaker connections, enable wiring, and tone mode were checked |
| Tone difficult to hear | Tone amplitude was increased; sound was then reported |
| Final voice test | Live playback was confirmed after returning to microphone mode |

## 7. Demonstration

The live playback test demonstrated the complete path:

**Singing or speech → INMP441 → ESP32 buffer → MAX98357A → speaker.**

For a recorded demonstration, show the hardware, speak near the microphone, and capture the corresponding speaker output. Keep the speaker away from the microphone to reduce feedback.

**Demonstration video:** to be added. Live playback has been confirmed, but a video has not yet been supplied for this portfolio.

<!-- After uploading the demonstration to GitHub, paste its actual video URL here. -->

## 8. Conclusion and Next Steps

The Week 2 objective was achieved: microphone audio was captured at a configured 16 kHz sampling rate, stored in a buffer, and played through the MAX98357A and speaker. Serial plotting helped validate acquisition, while a generated tone helped separate output troubleshooting from microphone troubleshooting.

The next stage is to preserve the working loopback sketch and add audio processing incrementally. Filtering, pitch shifting, and mixing will build on this audio path to create the vocal harmony effect. Longer-duration stability also needs evaluation because the input and output currently use separate clock-generating ports.

