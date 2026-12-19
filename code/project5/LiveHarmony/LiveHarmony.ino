#include <Arduino.h>
#include <driver/i2s.h>
#include <math.h>

// ---------- USER SETTINGS ----------

constexpr bool AUTO_KEY_ENABLED = true;
constexpr int KEY_ROOT = 4;          // C=0,C#=1,D=2,D#=3,E=4,F=5,F#=6,G=7,G#=8,A=9,A#=10,B=11 (fallback if auto key is on)
constexpr bool KEY_MINOR = false;    // true = natural minor

// The 16-tap average muffles the voice. Keep it off for the harmony,
// turn it on again when you repeat the Week 3 filter tests.
constexpr bool FILTER_ENABLED = false;
constexpr int FILTER_LENGTH = 4;     // 2, 4, 8, or 16
constexpr int MIC_SLOT = 0;          // 0 = slot A, 1 = slot B
constexpr float VOLUME = 1.0f;

// Levels are ADDED to the lead (lead stays at full level).
constexpr float UPPER_LEVEL = 0.60f; // voice a diatonic third above (0 = off)
constexpr float LOWER_LEVEL = 0.40f; // voice a diatonic third below (0 = off)
constexpr bool HARMONY_ENABLED = (UPPER_LEVEL > 0.0f) || (LOWER_LEVEL > 0.0f);

constexpr bool CAPTURE_ENABLED = false; // true = capture and pause after 8 s
constexpr bool PRINT_TIMING = false;    // true for Monitor, false for Plotter
constexpr unsigned long CAPTURE_DELAY_MS = 8000;

// ---------- AUDIO CONFIGURATION ----------

constexpr i2s_port_t MIC_PORT = I2S_NUM_0;
constexpr i2s_port_t SPK_PORT = I2S_NUM_1;

constexpr int MIC_SCK = 26;
constexpr int MIC_WS  = 27;
constexpr int MIC_SD  = 33;

constexpr int SPK_BCLK = 14;
constexpr int SPK_LRC  = 15;
constexpr int SPK_DIN  = 22;

constexpr int SAMPLE_RATE = 16000;
constexpr int BLOCK_FRAMES = 128;
constexpr unsigned long BLOCK_BUDGET_US =
    1000000UL * BLOCK_FRAMES / SAMPLE_RATE;

// Fewer DMA buffers = less latency. Raise SPK_DMA_BUFFERS to 3 if you hear crackles.
constexpr int MIC_DMA_BUFFERS = 3;
constexpr int SPK_DMA_BUFFERS = 2;

static_assert(KEY_ROOT >= 0 && KEY_ROOT < 12, "Use a key root from 0 to 11");
static_assert(FILTER_LENGTH == 2 || FILTER_LENGTH == 4 ||
              FILTER_LENGTH == 8 || FILTER_LENGTH == 16,
              "Use filter length 2, 4, 8, or 16");
static_assert(MIC_SLOT == 0 || MIC_SLOT == 1, "Use microphone slot 0 or 1");
static_assert(VOLUME >= 0.0f && VOLUME <= 1.0f, "Use volume from 0 to 1");
static_assert(UPPER_LEVEL >= 0.0f && UPPER_LEVEL <= 1.0f, "Use level from 0 to 1");
static_assert(LOWER_LEVEL >= 0.0f && LOWER_LEVEL <= 1.0f, "Use level from 0 to 1");

int32_t inputBuffer[BLOCK_FRAMES * 2];
int32_t outputBuffer[BLOCK_FRAMES * 2];
int32_t originalSamples[BLOCK_FRAMES];
int32_t mixedSamples[BLOCK_FRAMES];

unsigned long playbackStart = 0;
unsigned long peakProcessingUs = 0;
bool captureFinished = false;

const char *const NOTE_NAMES[12] = {
  "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

// ---------- MOVING AVERAGE ----------

int32_t filterHistory[FILTER_LENGTH] = {};
int filterIndex = 0;
int64_t runningSum = 0;

int32_t movingAverage(int32_t sample) {
  runningSum -= filterHistory[filterIndex];
  filterHistory[filterIndex] = sample;
  runningSum += sample;

  if (++filterIndex == FILTER_LENGTH) {
    filterIndex = 0;
  }

  return static_cast<int32_t>(runningSum / FILTER_LENGTH);
}

// ---------- PITCH DETECTION ----------

// Pitch detection uses a 4 kHz copy of the original microphone signal.
constexpr int PITCH_DECIMATION = 4;
constexpr int PITCH_RATE = SAMPLE_RATE / PITCH_DECIMATION;
constexpr int PITCH_BUFFER_SIZE = 256;
constexpr int PITCH_BUFFER_MASK = PITCH_BUFFER_SIZE - 1;
constexpr int PITCH_WINDOW = 128;
constexpr int MIN_LAG = 6;
constexpr int MAX_LAG = 54;

float pitchBuffer[PITCH_BUFFER_SIZE] = {};
int pitchWrite = 0;
int pitchSamples = 0;
int32_t decimationSum = 0;
int decimationCount = 0;
int blocksSincePitchCheck = 0;

void feedPitchDetector(int32_t sample) {
  decimationSum += sample;
  if (++decimationCount < PITCH_DECIMATION) {
    return;
  }

  pitchBuffer[pitchWrite] = decimationSum / 33554432.0f;
  pitchWrite = (pitchWrite + 1) & PITCH_BUFFER_MASK;

  if (pitchSamples < PITCH_BUFFER_SIZE) {
    ++pitchSamples;
  }

  decimationSum = 0;
  decimationCount = 0;
}

// Returns the MIDI note, or -1 if there is no clear pitch.
// periodSamples = pitch period measured in 16 kHz samples.
int detectPitch(float &periodSamples) {
  if (pitchSamples < PITCH_WINDOW + MAX_LAG) {
    return -1;
  }

  const int start = pitchWrite + PITCH_BUFFER_SIZE - PITCH_WINDOW;
  float energy = 0.0f;

  for (int i = 0; i < PITCH_WINDOW; ++i) {
    const float sample = pitchBuffer[(start + i) & PITCH_BUFFER_MASK];
    energy += sample * sample;
  }

  if (energy < 0.000001f) {
    return -1;
  }

  // Find the first strong match between the signal and a delayed copy.
  float difference[MAX_LAG + 1] = {};
  float cumulative = 0.0f;

  for (int lag = 1; lag <= MAX_LAG; ++lag) {
    float sum = 0.0f;

    for (int i = 0; i < PITCH_WINDOW; ++i) {
      const int index = start + i;
      const float delta =
          pitchBuffer[index & PITCH_BUFFER_MASK] -
          pitchBuffer[(index - lag) & PITCH_BUFFER_MASK];
      sum += delta * delta;
    }

    cumulative += sum;
    difference[lag] = cumulative > 0.0f ? sum * lag / cumulative : 1.0f;
  }

  for (int lag = MIN_LAG; lag < MAX_LAG; ++lag) {
    const float left = difference[lag - 1];
    const float center = difference[lag];
    const float right = difference[lag + 1];

    if (center < 0.20f && center <= left && center < right) {
      const float curvature = left - 2.0f * center + right;
      const float offset = 0.5f * (left - right) / curvature;
      const float refinedLag = lag + offset;
      const float frequency = PITCH_RATE / refinedLag;

      periodSamples = refinedLag * PITCH_DECIMATION;
      return static_cast<int>(
          lroundf(69.0f + 12.0f * log2f(frequency / 440.0f)));
    }
  }

  return -1;
}

// ---------- AUTOMATIC KEY ESTIMATION ----------

constexpr int KEY_CHECK_FRAMES = 8;      // was 16: estimate every ~256 ms
constexpr float KEY_MIN_TOTAL = 20.0f;   // was 45: about 0.6 s of singing
constexpr float KEY_MIN_NOTE_WEIGHT = 2.0f;
constexpr int KEY_MIN_DISTINCT = 3;      // was 4
constexpr int KEY_CONFIRMATIONS = 2;     // was 3

int activeKeyRoot = KEY_ROOT;
bool activeKeyMinor = KEY_MINOR;
bool automaticKeySelected = false;

void updateKeyEstimate(int midiNote) {
  if (midiNote < 0) {
    return;
  }

  static const float keyProfiles[2][12] = {
    {6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f,
     2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f},
    {6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f,
     2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f}
  };

  static float noteWeights[12] = {};
  static int framesSinceEstimate = 0;
  static int pendingKey = -1;
  static int matchingEstimates = 0;

  for (int note = 0; note < 12; ++note) {
    noteWeights[note] *= 0.995f;
  }
  noteWeights[midiNote % 12] += 1.0f;

  if (++framesSinceEstimate < KEY_CHECK_FRAMES) {
    return;
  }
  framesSinceEstimate = 0;

  float noteTotal = 0.0f;
  int distinctNotes = 0;

  for (int note = 0; note < 12; ++note) {
    noteTotal += noteWeights[note];
    if (noteWeights[note] >= KEY_MIN_NOTE_WEIGHT) {
      ++distinctNotes;
    }
  }

  if (noteTotal < KEY_MIN_TOTAL || distinctNotes < KEY_MIN_DISTINCT) {
    pendingKey = -1;
    matchingEstimates = 0;
    return;
  }

  const float noteMean = noteTotal / 12.0f;
  float noteVariance = 0.0f;

  for (int note = 0; note < 12; ++note) {
    const float centered = noteWeights[note] - noteMean;
    noteVariance += centered * centered;
  }

  if (noteVariance <= 0.0f) {
    return;
  }

  int bestKey = -1;
  float bestScore = -2.0f;
  float secondScore = -2.0f;

  for (int mode = 0; mode < 2; ++mode) {
    const float *profile = keyProfiles[mode];
    float profileMean = 0.0f;

    for (int note = 0; note < 12; ++note) {
      profileMean += profile[note];
    }
    profileMean /= 12.0f;

    float profileVariance = 0.0f;
    for (int note = 0; note < 12; ++note) {
      const float centered = profile[note] - profileMean;
      profileVariance += centered * centered;
    }

    const float denominator = sqrtf(noteVariance * profileVariance);

    for (int root = 0; root < 12; ++root) {
      float similarity = 0.0f;

      for (int note = 0; note < 12; ++note) {
        const int relativeNote = (note + 12 - root) % 12;
        similarity += (noteWeights[note] - noteMean) *
                      (profile[relativeNote] - profileMean);
      }

      const float score = similarity / denominator;
      if (score > bestScore) {
        secondScore = bestScore;
        bestScore = score;
        bestKey = mode * 12 + root;
      } else if (score > secondScore) {
        secondScore = score;
      }
    }
  }

  // Keep the current key until one candidate has a clear lead.
  if (bestScore < 0.55f || bestScore - secondScore < 0.03f) {
    pendingKey = -1;
    matchingEstimates = 0;
    return;
  }

  if (bestKey != pendingKey) {
    pendingKey = bestKey;
    matchingEstimates = 1;
    return;
  }

  if (matchingEstimates < KEY_CONFIRMATIONS &&
      ++matchingEstimates == KEY_CONFIRMATIONS) {
    activeKeyRoot = bestKey % 12;
    activeKeyMinor = bestKey >= 12;
    automaticKeySelected = true;
  }
}

// Semitone shift needed to land 'steps' scale degrees above (+) or below (-)
// the sung note. A note outside the key is snapped to the nearest scale note
// first, so there is always a harmony instead of silence.
int harmonyShift(int midiNote, int steps) {
  static const int major[] = {0, 2, 4, 5, 7, 9, 11};
  static const int minor[] = {0, 2, 3, 5, 7, 8, 10};

  const int *scale = activeKeyMinor ? minor : major;
  const int pitchClass = (midiNote + 12 - activeKeyRoot) % 12;

  // d = 7 is the root one octave up, so notes near B/C snap correctly.
  int degree = 0;
  int bestDistance = 99;
  for (int d = 0; d <= 7; ++d) {
    const int note = scale[d % 7] + (d == 7 ? 12 : 0);
    const int distance = note > pitchClass ? note - pitchClass
                                           : pitchClass - note;
    if (distance < bestDistance) {
      bestDistance = distance;
      degree = d;
    }
  }

  int target = degree + steps;
  int octave = 0;
  while (target < 0) { target += 7; --octave; }
  while (target >= 7) { target -= 7; ++octave; }

  return scale[target] + 12 * octave - pitchClass;
}

// ---------- HARMONY PROCESSOR ----------

// Two-tap delay-line pitch shifter. The window (sweep) is set to
// 2 * m * pitch period, so the two taps are a whole number of periods apart
// and add in phase. That removes most of the warble of a fixed window.

constexpr int HARMONY_BUFFER_SIZE = 1024;
constexpr int MIN_DELAY = 16;
constexpr float TARGET_HALF_SWEEP = 200.0f;  // ~12 ms; smaller = less lag, more roughness
constexpr float MIN_SWEEP = 160.0f;
constexpr float MAX_SWEEP = 760.0f;          // MIN_DELAY + MAX_SWEEP must stay < buffer size
constexpr float HARMONY_SMOOTHING = 0.01f;   // ratio and level smoothing (per sample)
constexpr float SWEEP_SMOOTHING = 0.0003f;   // window length changes slowly on purpose

struct HarmonyVoice {
  float phase;
  float ratio;
  float targetRatio;
  float mix;
  float targetMix;
};

HarmonyVoice voices[2] = {
  {0.0f,  1.0f, 1.0f, 0.0f, 0.0f},   // third above
  {0.25f, 1.0f, 1.0f, 0.0f, 0.0f}    // third below
};

int32_t harmonyBuffer[HARMONY_BUFFER_SIZE] = {};
int harmonyWrite = 0;
float harmonySweep = 400.0f;
float targetSweep = 400.0f;

void updateHarmonyTarget() {
  static bool updateKeyThisCheck = false;
  static int missedChecks = 0;
  static int halfPeriods = 0;

  float period = 0.0f;
  const int midiNote = detectPitch(period);

  // Update the key's note history every other pitch check (32 ms).
  updateKeyThisCheck = !updateKeyThisCheck;
  if (AUTO_KEY_ENABLED && updateKeyThisCheck) {
    updateKeyEstimate(midiNote);
  }

  if (midiNote < 0) {
    // Hold the previous interval through a few missed pitch checks.
    if (missedChecks < 3) {
      ++missedChecks;
    }
    if (missedChecks == 3) {
      voices[0].targetMix = 0.0f;
      voices[1].targetMix = 0.0f;
    }
    return;
  }

  missedChecks = 0;

  // Window = 2 * m periods. Hysteresis keeps m from flipping back and forth.
  const float ideal = TARGET_HALF_SWEEP / period;
  if (halfPeriods == 0 || fabsf(ideal - halfPeriods) > 0.8f) {
    halfPeriods = lroundf(ideal);
    if (halfPeriods < 1) {
      halfPeriods = 1;
    }
  }
  targetSweep = fmaxf(MIN_SWEEP,
                      fminf(MAX_SWEEP, 2.0f * halfPeriods * period));

  voices[0].targetRatio = exp2f(harmonyShift(midiNote, +2) / 12.0f);
  voices[0].targetMix = UPPER_LEVEL;
  voices[1].targetRatio = exp2f(harmonyShift(midiNote, -2) / 12.0f);
  voices[1].targetMix = LOWER_LEVEL;
}

float readHarmonySample(float delaySamples) {
  float position = harmonyWrite - delaySamples;
  if (position < 0.0f) {
    position += HARMONY_BUFFER_SIZE;
  }

  int first = static_cast<int>(position);
  const float fraction = position - first;
  if (first >= HARMONY_BUFFER_SIZE) {
    first -= HARMONY_BUFFER_SIZE;  // guards against float rounding
  }
  const int second = (first + 1) % HARMONY_BUFFER_SIZE;
  const float a = harmonyBuffer[first];
  const float b = harmonyBuffer[second];

  return a + fraction * (b - a);
}

float shiftVoice(int index, float sweep, float invSweep) {
  HarmonyVoice &v = voices[index];

  v.ratio += HARMONY_SMOOTHING * (v.targetRatio - v.ratio);
  v.mix += HARMONY_SMOOTHING * (v.targetMix - v.mix);

  // Crossfade the two delay reads so each can reset at zero gain.
  const float phaseA = v.phase;
  const float phaseB = phaseA < 0.5f ? phaseA + 0.5f : phaseA - 0.5f;
  const float gainA = 1.0f - fabsf(2.0f * phaseA - 1.0f);
  const float delayA = MIN_DELAY + (1.0f - phaseA) * sweep;
  const float delayB = MIN_DELAY + (1.0f - phaseB) * sweep;

  const float shifted = gainA * readHarmonySample(delayA) +
                        (1.0f - gainA) * readHarmonySample(delayB);

  // ratio > 1 moves phase up, ratio < 1 moves it down (lower pitch).
  v.phase += (v.ratio - 1.0f) * invSweep;
  if (v.phase >= 1.0f) {
    v.phase -= 1.0f;
  } else if (v.phase < 0.0f) {
    v.phase += 1.0f;
  }

  return v.mix * shifted;
}

int32_t mixHarmony(int32_t lead) {
  harmonyBuffer[harmonyWrite] = lead;

  harmonySweep += SWEEP_SMOOTHING * (targetSweep - harmonySweep);
  const float invSweep = 1.0f / harmonySweep;

  // Lead stays at full level; the harmony voices are added on top.
  float out = static_cast<float>(lead);
  out += shiftVoice(0, harmonySweep, invSweep);
  out += shiftVoice(1, harmonySweep, invSweep);

  harmonyWrite = (harmonyWrite + 1) % HARMONY_BUFFER_SIZE;

  return static_cast<int32_t>(out);
}

// ---------- I2S SETUP ----------

void stopWithError(const char *message) {
  Serial.println(message);
  while (true) {
    delay(1000);
  }
}

void checkResult(esp_err_t result, const char *step) {
  if (result != ESP_OK) {
    Serial.printf("ERROR: %s: %s\n", step, esp_err_to_name(result));
    while (true) {
      delay(1000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  i2s_config_t micConfig = {};
  micConfig.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_RX);
  micConfig.sample_rate = SAMPLE_RATE;
  micConfig.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
  micConfig.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  micConfig.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  micConfig.dma_buf_count = MIC_DMA_BUFFERS;
  micConfig.dma_buf_len = BLOCK_FRAMES;
  micConfig.use_apll = false;

  i2s_pin_config_t micPins = {};
  micPins.mck_io_num = I2S_PIN_NO_CHANGE;
  micPins.bck_io_num = MIC_SCK;
  micPins.ws_io_num = MIC_WS;
  micPins.data_out_num = I2S_PIN_NO_CHANGE;
  micPins.data_in_num = MIC_SD;

  checkResult(i2s_driver_install(MIC_PORT, &micConfig, 0, nullptr),
              "Installing microphone driver");
  checkResult(i2s_set_pin(MIC_PORT, &micPins), "Setting microphone pins");

  i2s_config_t spkConfig = micConfig;
  spkConfig.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
  spkConfig.dma_buf_count = SPK_DMA_BUFFERS;
  spkConfig.tx_desc_auto_clear = true;

  i2s_pin_config_t spkPins = {};
  spkPins.mck_io_num = I2S_PIN_NO_CHANGE;
  spkPins.bck_io_num = SPK_BCLK;
  spkPins.ws_io_num = SPK_LRC;
  spkPins.data_out_num = SPK_DIN;
  spkPins.data_in_num = I2S_PIN_NO_CHANGE;

  checkResult(i2s_driver_install(SPK_PORT, &spkConfig, 0, nullptr),
              "Installing speaker driver");
  checkResult(i2s_set_pin(SPK_PORT, &spkPins), "Setting speaker pins");
  checkResult(i2s_zero_dma_buffer(SPK_PORT), "Clearing speaker buffer");

  playbackStart = millis();
}

// ---------- CONTINUOUS PLAYBACK ----------

void loop() {
  if (captureFinished) {
    delay(10);
    return;
  }

  size_t totalRead = 0;

  while (totalRead < sizeof(inputBuffer)) {
    size_t bytesRead = 0;

    checkResult(
        i2s_read(MIC_PORT,
                 reinterpret_cast<uint8_t *>(inputBuffer) + totalRead,
                 sizeof(inputBuffer) - totalRead,
                 &bytesRead, pdMS_TO_TICKS(1000)),
        "Reading microphone");

    if (bytesRead == 0) {
      stopWithError("ERROR: No microphone data");
    }
    totalRead += bytesRead;
  }

  const unsigned long processingStart = micros();

  for (int i = 0; i < BLOCK_FRAMES; ++i) {
    const int32_t original = inputBuffer[2 * i + MIC_SLOT] / 256;
    const int32_t lead = FILTER_ENABLED ? movingAverage(original) : original;

    int32_t mixed = lead;
    if (HARMONY_ENABLED) {
      feedPitchDetector(original);
      mixed = mixHarmony(lead);
    }

    if (CAPTURE_ENABLED) {
      originalSamples[i] = original;
      mixedSamples[i] = mixed;
    }

    const float scaled = mixed * VOLUME;
    const float limited = fmaxf(-8388608.0f, fminf(8388607.0f, scaled));
    const int32_t output = static_cast<int32_t>(limited) * 256;

    outputBuffer[2 * i] = output;
    outputBuffer[2 * i + 1] = output;
  }

  // Each block is 8 ms, so two blocks give a 16 ms check interval.
  if (HARMONY_ENABLED && ++blocksSincePitchCheck == 2) {
    blocksSincePitchCheck = 0;
    updateHarmonyTarget();
  }

  const unsigned long processingUs = micros() - processingStart;
  if (processingUs > peakProcessingUs) {
    peakProcessingUs = processingUs;
  }

  size_t totalWritten = 0;

  while (totalWritten < sizeof(outputBuffer)) {
    size_t bytesWritten = 0;

    checkResult(
        i2s_write(SPK_PORT,
                  reinterpret_cast<const uint8_t *>(outputBuffer) + totalWritten,
                  sizeof(outputBuffer) - totalWritten,
                  &bytesWritten, pdMS_TO_TICKS(1000)),
        "Writing speaker");

    if (bytesWritten == 0) {
      stopWithError("ERROR: Speaker transfer stalled");
    }
    totalWritten += bytesWritten;
  }

  if (CAPTURE_ENABLED && millis() - playbackStart >= CAPTURE_DELAY_MS) {
    checkResult(i2s_stop(MIC_PORT), "Stopping input");
    checkResult(i2s_zero_dma_buffer(SPK_PORT), "Silencing output");
    checkResult(i2s_stop(SPK_PORT), "Stopping output");
    captureFinished = true;

    if (PRINT_TIMING) {
      const char *keySource = !AUTO_KEY_ENABLED ? "manual" :
                              automaticKeySelected ? "estimated" : "fallback";

      Serial.printf("Active key = %s %s (%s)\n",
                    NOTE_NAMES[activeKeyRoot],
                    activeKeyMinor ? "minor" : "major",
                    keySource);
      Serial.printf("Peak processing time = %lu us\n", peakProcessingUs);
      Serial.printf("Block budget = %lu us\n", BLOCK_BUDGET_US);
    }

    for (int i = 0; i < BLOCK_FRAMES; ++i) {
      Serial.print("Original:");
      Serial.print(originalSamples[i] / 256.0, 3);
      Serial.print("\tHarmonyMix:");
      Serial.println(mixedSamples[i] / 256.0, 3);
    }

    Serial.flush();
  }
}