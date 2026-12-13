#include <Arduino.h>
#include <driver/i2s_std.h>

// INMP441 on LILYGO T4-S3. The microphone is not tested until it is wired:
// SCK->GPIO21, WS->GPIO38, SD->GPIO47, L/R->GND, VDD->3V3, GND->GND.
namespace {
constexpr gpio_num_t kMicBclk = GPIO_NUM_21;
constexpr gpio_num_t kMicWs = GPIO_NUM_38;
constexpr gpio_num_t kMicData = GPIO_NUM_47;
constexpr uint32_t kSampleRate = 16000;
constexpr size_t kFramesPerRead = 256;

i2s_chan_handle_t micRx = nullptr;
int32_t rawSamples[kFramesPerRead];
}

bool startMicrophoneI2s() {
  i2s_chan_config_t channelConfig =
      I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  channelConfig.dma_desc_num = 6;
  channelConfig.dma_frame_num = kFramesPerRead;

  esp_err_t err = i2s_new_channel(&channelConfig, nullptr, &micRx);
  if (err != ESP_OK) {
    Serial.printf("FAIL: i2s_new_channel: %s (%d)\n", esp_err_to_name(err), err);
    return false;
  }

  i2s_std_config_t config = {};
  config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(kSampleRate);
  config.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
      I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO);
  config.slot_cfg.slot_mask = I2S_STD_SLOT_LEFT;
  config.gpio_cfg.mclk = I2S_GPIO_UNUSED;
  config.gpio_cfg.bclk = kMicBclk;
  config.gpio_cfg.ws = kMicWs;
  config.gpio_cfg.dout = I2S_GPIO_UNUSED;
  config.gpio_cfg.din = kMicData;
  config.gpio_cfg.invert_flags = {};

  err = i2s_channel_init_std_mode(micRx, &config);
  if (err != ESP_OK) {
    Serial.printf("FAIL: I2S standard-mode setup: %s (%d)\n", esp_err_to_name(err), err);
    i2s_del_channel(micRx);
    micRx = nullptr;
    return false;
  }

  err = i2s_channel_enable(micRx);
  if (err != ESP_OK) {
    Serial.printf("FAIL: I2S enable: %s (%d)\n", esp_err_to_name(err), err);
    i2s_del_channel(micRx);
    micRx = nullptr;
    return false;
  }

  Serial.println("PASS: I2S microphone receiver initialized at 16 kHz, 32-bit, left slot.");
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1200);
  Serial.println("\nLILYGO T4-S3 / INMP441 diagnostic");
  Serial.println("Expected mic wiring: VDD=3V3, GND=GND, SCK=21, WS=38, SD=47, L/R=GND");
  Serial.println("No microphone detected automatically: connect it before judging sample levels.");

  if (!startMicrophoneI2s()) {
    Serial.println("I2S setup failed. Check board selection, ESP32 core version and pin assignment.");
    while (true) delay(1000);
  }
}

void loop() {
  static uint64_t sumSquares = 0;
  static uint64_t sumAbs = 0;
  static uint32_t sampleCount = 0;
  static int32_t peak = 0;
  static uint32_t reportAt = millis();

  size_t bytesRead = 0;
  const esp_err_t err = i2s_channel_read(
      micRx, rawSamples, sizeof(rawSamples), &bytesRead, 1000);
  if (err != ESP_OK || bytesRead == 0 || bytesRead % sizeof(int32_t) != 0) {
    Serial.printf("FAIL: I2S read: %s (%d), bytes=%u\n",
                  esp_err_to_name(err), err, static_cast<unsigned>(bytesRead));
    delay(500);
    return;
  }

  const size_t count = bytesRead / sizeof(int32_t);
  for (size_t i = 0; i < count; ++i) {
    // INMP441 data is 24-bit and left-justified in the 32-bit I2S slot.
    const int32_t sample = rawSamples[i] >> 16;
    const int32_t magnitude = sample < 0 ? -sample : sample;
    if (magnitude > peak) peak = magnitude;
    sumAbs += static_cast<uint32_t>(magnitude);
    sumSquares += static_cast<uint64_t>(static_cast<int64_t>(sample) * sample);
  }
  sampleCount += count;

  if (millis() - reportAt >= 1000) {
    const uint32_t meanAbs = sampleCount ? static_cast<uint32_t>(sumAbs / sampleCount) : 0;
    const uint32_t rms = sampleCount ? static_cast<uint32_t>(sqrt(
        static_cast<double>(sumSquares) / sampleCount)) : 0;
    Serial.printf("I2S read OK | samples=%lu | mean_abs=%lu | RMS=%lu | peak=%ld\n",
                  static_cast<unsigned long>(sampleCount),
                  static_cast<unsigned long>(meanAbs),
                  static_cast<unsigned long>(rms),
                  static_cast<long>(peak));
    sumSquares = 0;
    sumAbs = 0;
    sampleCount = 0;
    peak = 0;
    reportAt = millis();
  }
}
