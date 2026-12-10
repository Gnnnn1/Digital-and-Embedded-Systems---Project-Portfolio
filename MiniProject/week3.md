---
title: "Week 3 – Moving Average Filter Implementation"
course: "ELIC 329 – Digital and Embedded Systems"
project: "Real-Time Audio Processing Using ESP32"
week: 3
---

# Week 3 – Moving Average Filter Implementation

## 1. Introduction

The goal of Week 3 was to implement a moving average filter in the real-time audio path. The filter was selected to reduce noise by smoothing the audio samples.

The work also examined how filter length affects audio quality, memory requirements and processing. Additional attention was given to retaining previous samples between DMA blocks so that filtering could continue without discontinuities.

## 2. Design

### 2.1 Moving average filter

The moving average filter calculates each output sample using the current input sample and a specified number of previous samples.

The filter equation is:

\[
y[n] = \frac{1}{N}\sum_{k=0}^{N-1}x[n-k]
\]

Where:

- \(x[n]\) is the current input sample.
- \(y[n]\) is the filtered output sample.
- \(N\) is the filter length.

The moving average filter acts as a low-pass filter. Increasing the filter length produces more smoothing, but can also reduce high-frequency speech content.

### 2.2 Filter length and audio quality

The report recorded the following effects:

| Filter length | Reported effect |
|---:|---|
| 2 | Slight noise reduction |
| 4 | Good balance between noise reduction and speech clarity |
| 8 | Noticeable smoothing and reduced high frequencies |
| 16 | Significant smoothing; speech becomes muffled |

As filter length increased, random noise decreased and the audio became smoother. However, high-frequency speech sounds were reduced and speech clarity gradually decreased.

For a 500 Hz test tone, the waveform became smoother as filter length increased.

### 2.3 Retaining samples across DMA blocks

A four-sample moving average filter is:

\[
y[n] = \frac{x[n]+x[n-1]+x[n-2]+x[n-3]}{4}
\]

The first output sample in a new DMA block depends on samples from the previous block. Therefore, the filter must retain its previous sample history between blocks.

If the filter memory is cleared at each block boundary:

- Filter discontinuities can occur.
- Distortion can be introduced.
- Audio clicks can occur.
- The moving average calculation becomes incorrect.

Retaining previous samples allows the filter to operate continuously across DMA block boundaries.

## 3. Code

### 3.1 Filter implementation logic

The moving average filter requires access to the current input sample and the preceding \(N-1\) samples. It calculates their average to produce the output sample.

The filter implementation must preserve its sample history between processing blocks. This is particularly important when audio is processed in DMA-sized blocks.

### 3.2 Code files and source links

The uploaded report explains the filter and its operation but does not contain the actual source-code listing. Add the implemented source files to the repository and update these suggested links:

- `[Moving average filter source](../source/week3/moving_average_filter.ino)`
- `[Audio processing source](../source/week3/audio_processing.ino)`
- `[Filter test source](../source/week3/filter_test.ino)`

These are suggested paths and must be changed if the repository uses different filenames.

## 4. Simulation and Testing

### 4.1 Filter-length observations

The filter was considered at lengths of 2, 4, 8 and 16 samples.

The recorded observations were:

- Random noise decreased as filter length increased.
- High-frequency speech sounds were reduced.
- Audio became smoother.
- Speech clarity gradually decreased.

The four-sample filter was reported to provide a good balance between noise reduction and speech clarity.

### 4.2 500 Hz test tone

For a 500 Hz test tone, the waveform became smoother as the filter length increased. The report does not provide numerical waveform measurements or individual waveform screenshots for each filter length. Add the actual screenshots if they are available.

### 4.3 Expected and observed results

| Filter length | Expected behaviour based on filter design | Reported observation |
|---:|---|---|
| 2 | Small amount of smoothing | Slight noise reduction |
| 4 | Moderate smoothing | Good balance of noise reduction and speech clarity |
| 8 | Stronger smoothing | Reduced high-frequency content |
| 16 | Strong smoothing | Speech became muffled |

### 4.4 Memory requirements

The report states that each stored sample uses 4 bytes.

| Filter length | Memory required |
|---:|---:|
| 2 | 8 bytes |
| 4 | 16 bytes |
| 8 | 32 bytes |
| 16 | 64 bytes |

The memory requirement increases with filter length because more previous samples must be stored.

## 5. Hardware Implementation and Real-Time Performance

### 5.1 Role of DMA

DMA (Direct Memory Access) transfers audio samples between peripherals and memory without constant CPU intervention.

The documented processing sequence is:

1. The I²S microphone collects audio.
2. DMA stores samples in memory buffers.
3. The CPU accesses a completed buffer.
4. The samples are filtered.
5. Processed samples are written to an output buffer.
6. DMA transfers the output buffer to the speaker.
7. At the same time, DMA continues acquiring the next block of microphone samples.

The reported advantages are reduced CPU overhead, continuous audio streaming, fewer dropped samples and reliable real-time operation.

### 5.2 Audio block duration

The documented system parameters are:

| Parameter | Value |
|---|---:|
| Sample rate | 16 kHz |
| Frame count | 256 |

The block duration is:

\[
T = \frac{256}{16000} = 0.016\text{ s} = 16\text{ ms}
\]

The report states that the measured processing time remained well below the available 16 ms processing window:

\[
\text{Processing Time} < 16000\ \mu s
\]

No exact processing-time value is supplied in the report.

### 5.3 Performance results

- Audio playback remained continuous during testing.
- DMA acquisition and playback operated correctly while filtering was performed.
- The processing requirement remained within the available block period, according to the report.

**Evidence to include:** Add photographs of the assembled hardware and any available test setup to `assets/week3/`. Add the actual filter waveforms and timing measurements if available.

## 6. Reflection

Week 3 demonstrated the relationship between digital filtering, memory use and real-time processing. The moving average filter reduced noise by smoothing sample values. However, increasing the filter length also removed more high-frequency content, which could make speech sound muffled.

The four-sample filter provided the reported balance between noise reduction and speech clarity. The memory table also showed that longer filters require more storage for previous samples.

An important implementation lesson was that filter history must be retained between DMA blocks. Clearing the history at every block would create discontinuities and could introduce audible clicks. This illustrates why state must be maintained in a streaming digital signal-processing system.

The DMA processing sequence also demonstrated how acquisition, processing and playback can operate concurrently. With a 256-sample block at 16 kHz, the system has a 16 ms block period. Processing must finish within this interval to maintain continuous audio.

## 7. Week 3 Progress Summary

- Implemented a moving average filtering approach.
- Examined filter lengths of 2, 4, 8 and 16 samples.
- Compared noise reduction and speech clarity.
- Recorded memory requirements for each filter length.
- Identified the need to retain previous samples between DMA blocks.
- Documented the DMA audio-processing sequence.
- Calculated a 16 ms audio block duration using 256 samples at 16 kHz.
- Reported continuous playback while filtering and DMA transfers were operating.

**Next step:** Add the actual source code, filter waveform screenshots and measured processing-time results to complete the evidence for this week.
