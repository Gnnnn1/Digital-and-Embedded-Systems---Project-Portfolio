# Week 3 – Audio Sampling and Basic DSP

[← Project 5 Main Page](../project5.md)

## 1. Introduction

We tested how much we could smooth the microphone signal before speech lost clarity. We compared four moving-average lengths and checked whether the ESP32 could filter each block while audio continued to play.

## 2. Design Summary

### Sampling and processing time

We sampled at **16 kHz** and selected one 24-bit microphone sample from each pair of 32-bit I²S slots. We used signed 32-bit values for the filter history.

| Week 3 parameter | Calculation | Result |
|---|---|---:|
| Samples per mono block | One selected sample per frame | 256 |
| Raw input block | 256 frames × 2 slots × 4 bytes | 2,048 bytes |
| Selected mono block | 256 samples × 4 bytes | 1,024 bytes |
| Time available per block | 256 ÷ 16,000 | 16 ms |

DMA filled the next input buffer while the CPU processed the current block. The 16 ms interval sets the processing budget. Measuring total microphone-to-speaker delay would also require accounting for the input and output queues.

### Moving-average low-pass filter

For a window of $N$ samples, each output is the mean of the current sample and the previous $N-1$ samples.

$$
y[n] = \frac{1}{N}\sum_{k=0}^{N-1}x[n-k]
$$

We used a circular history buffer and a running sum. Each new sample replaces the oldest value, so the CPU only needs one subtraction and one addition to update the sum. The [movingAverage function](../../code/project5/LiveHarmony/LiveHarmony.ino#L71-L87) in the later live sketch preserves this logic.

```cpp
runningSum -= filterHistory[filterIndex];
filterHistory[filterIndex] = sample;
runningSum += sample;

if (++filterIndex == FILTER_LENGTH) {
  filterIndex = 0;
}

return static_cast<int32_t>(runningSum / FILTER_LENGTH);
```

## 3. Testing and Results

### Speech and 500 Hz tone

We listened to the unfiltered signal and compared it with the output at 2, 4, 8 and 16 samples. We also used a 500 Hz tone to observe how the waveform changed. Longer windows produced a smoother trace. **Four samples gave the best balance for speech** in our listening test.

| Length | History memory | Calculated −3 dB cutoff | First null | Listening observation |
|---:|---:|---:|---:|---|
| 2 | 8 bytes | 4,000 Hz | 8,000 Hz | Slight noise reduction |
| **4** | **16 bytes** | **1,822 Hz** | **4,000 Hz** | **Less noise with clear speech** |
| 8 | 32 bytes | 892 Hz | 2,000 Hz | High-frequency detail was less distinct |
| 16 | 64 bytes | 444 Hz | 1,000 Hz | Speech sounded muffled |

![Calculated magnitude responses for moving averages of 2, 4, 8 and 16 samples at a 16 kHz sample rate.](../../assets/project5/filter-response.png)

The chart shows the ideal filter response. The first null occurs at $f_s/N$. At 500 Hz the calculated loss is about **0.21 dB** for four samples and **3.91 dB** for sixteen. This helps explain why a smoother waveform did not always sound clearer.

<details>
<summary>View an illustrative waveform comparison</summary>

![Illustration of the same waveform before and after moving-average smoothing](../../assets/project5/filter-example.png)

The blue trace shows the input and the red trace shows the smoothed output. This illustration is a simulation. The listening observations above came from the hardware test.

</details>

### Real-time operation

Processing stayed below **16,000 µs per 256-frame block** and playback remained continuous. We recorded the timing bound only, so we cannot calculate an exact CPU utilization percentage.

## 4. Challenges and Solutions

The first sample of each block still depends on the previous block. For example, if the last three samples were 8, 12 and 16 and the next block starts with 20, the correct four-sample average is 14. Clearing the history would give 5. Keeping the history and running sum between calls avoids this artificial jump.

The four-sample filter remained available for later tests. We disabled it by default for the final harmony playback to preserve the original vocal detail.

## 5. Individual Contributions

- **Gian Lau** led the [moving-average implementation](../../code/project5/LiveHarmony/LiveHarmony.ino#L71-L87) and shared the hardware, timing and listening tests with Amy.
- **Amy Copegog** documented the [filter comparison and timing results](#3-testing-and-results) and worked with Gian on the hardware and audio tests.

## 6. Next Steps

Use the working audio path to record a short phrase, estimate its pitch and key, and compare the original with upper and lower harmonies. Reduce the processing block to 128 frames for the application stage.

[← Week 2](week2.md) · [Continue to Week 4 →](week4.md)
