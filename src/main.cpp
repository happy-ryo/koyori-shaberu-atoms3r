// しゃべる傾き計とおみくじ: ATOM S3R + Atomic Echo Base の単体サンプル。
// ボタン短押し = いまの傾きを数字で読み上げる / 振る = おみくじ / USB シリアル = かなの 1 行を読み上げる。
#include <KoyoriVoice.h>
#include <voice_notice.h>  // Koyori-TTS Nano 同梱の音声利用条件（ビルド時に取り込む）
#include <M5Unified.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include <cmath>

// 音は M5Unified の Speaker を通さず、Echo Base の ES8311 を直接設定して I2S に書く。
// （M5Unified 0.3.0 の atomic_echo 経路では、この機体で音が出なかったため。）
static I2SClass i2s;
static double micSum; static long micN;  // 再生中にマイクが拾った大きさ（音が出たかの自己確認用）
static bool wr(uint8_t dev, uint8_t reg, uint8_t v) { Wire.beginTransmission(dev); Wire.write(reg); Wire.write(v); return Wire.endTransmission() == 0; }
static bool audioBegin() {
  Wire.begin(38, 39, 100000);
  static const uint8_t es[][2] = {{0x00,0x80},{0x01,0xBF},{0x02,0x18},{0x0D,0x01},{0x0E,0x02},{0x12,0x00},{0x13,0x10},{0x14,0x10},{0x17,0xBF},{0x1C,0x6A},
                                  {0x32,0xBF},  // DAC の音量。0xBF = 0 dB、0xFF = +32 dB。大きさはここで調整する。
                                  {0x37,0x08}};
  bool ok = true; for (auto& r : es) ok &= wr(0x18, r[0], r[1]);
  ok &= wr(0x43,0x03,0xFF) & wr(0x43,0x05,0xFF) & wr(0x43,0x07,0x00) & wr(0x43,0x0B,0x00);  // アンプを有効にする
  i2s.setPins(8, 6, 5, 7);
  return i2s.begin(I2S_MODE_STD, 24000, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO) && ok;
}
static bool playBlock(const int16_t* x, int n) {  // 24 kHz モノラルを左右に複製して書く。書き込みが再生の速さで待つ。
  static int16_t out[512], in[512];
  for (int i = 0; i < n; i++) out[2*i] = out[2*i+1] = x[i];
  i2s.write((uint8_t*)out, n * 4);
  int got = i2s.readBytes((char*)in, n * 4) / 4;
  for (int i = 0; i < got; i++) { micSum += double(in[2*i]) * in[2*i]; micN++; }
  return true;
}

static koyori::Voice voice;
static bool ready;

static void show(const char* big, const char* small) {
  M5.Display.fillScreen(0);
  M5.Display.setFont(&fonts::lgfxJapanGothic_24);
  M5.Display.setCursor(4, 30);
  M5.Display.print(big);
  M5.Display.setFont(&fonts::lgfxJapanGothic_12);
  M5.Display.setCursor(4, 80);
  M5.Display.print(small);
}

static void idle() { show("こより", "押す: かたむき\n振る: おみくじ\n声: つくよみちゃん"); }

// 1 文（休止込み 64 音素まで）を合成して鳴らし終わるまで待つ。
static bool say(const std::string& text) {
  if (!ready || !voice.prepare(text)) {
    Serial.printf("ERR %s\n", ready ? voice.error().c_str() : "no speaker");
    return false;
  }
  micSum = micN = 0;
  bool ok = voice.play(playBlock);
  static const int16_t quiet[256] = {};
  for (int i = 0; i < 12; i++) playBlock(quiet, 256);  // 末尾を押し出す
  Serial.printf("%s %s mic_rms=%.0f\n", ok ? "OK" : "ERR audio", voice.kana().c_str(), micN ? sqrt(micSum / micN) : -1.0);
  return ok;
}

static float gforce(float* tilt) {
  M5.Imu.update();
  auto a = M5.Imu.getImuData().accel;
  float g = sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
  if (tilt) *tilt = g > 0.1f ? acosf(fabsf(a.z) / g) * 57.29578f : 0;  // 画面を上にした水平が 0 度
  return g;
}

static void tilt() {
  float deg;
  gforce(&deg);
  int d = int(deg + 0.5f);
  char big[16], line[64];
  snprintf(big, sizeof big, "%d 度", d);
  show(big, "かたむき");
  if (d <= 1) snprintf(line, sizeof line, "ほぼ、すいへいです。");
  else snprintf(line, sizeof line, "かたむきは、%dどです。", d);
  say(line);
}

static void omikuji() {
  static const char* const lots[][3] = {
      {"大吉", "だいきちです。", "いいことが、ありそうですね。"},
      {"中吉", "ちゅうきちです。", "おちついて、すすめましょう。"},
      {"小吉", "しょうきちです。", "ちいさな、よいことがあります。"},
      {"吉", "きちです。", "いつもどおりで、だいじょうぶ。"},
      {"末吉", "すえきちです。", "あとから、よくなりますよ。"},
      {"凶", "きょうです。", "きょうは、ゆっくりやすみましょう。"},
  };
  auto& lot = lots[esp_random() % 6];
  show(lot[0], "おみくじ");
  say("きょうのうんせいは、");
  say(lot[1]);
  say(lot[2]);
}

void setup() {
  auto cfg = M5.config();
  cfg.fallback_board = m5::board_t::board_M5AtomS3R;
  cfg.internal_spk = false;
  cfg.internal_mic = false;
  M5.begin(cfg);
  Serial.setRxBufferSize(4096);
  Serial.begin(115200);
  Serial.println(voiceNotice);
  ready = audioBegin();
  idle();
}

void loop() {
  static std::string line;
  M5.update();
  bool acted = true;
  if (M5.BtnA.wasClicked()) tilt();
  else acted = false;
  float g = gforce(nullptr);
  static int strong; strong = g > 2.2f ? strong + 1 : 0;  // 振ったとみなす強さ。2 回続いたら採用（1 回きりの外れ値を捨てる）
  if (!acted && strong >= 2) { strong = 0; omikuji(); acted = true; }
  static bool imu; static unsigned last;
  if (imu && millis() - last > 300) { last = millis(); auto a = M5.Imu.getImuData().accel; Serial.printf("IMU g=%.2f x=%.2f y=%.2f z=%.2f type=%d\n", g, a.x, a.y, a.z, int(M5.Imu.getType())); }
  while (Serial.available()) {
    int c = Serial.read();
    if (c == '\r') continue;
    if (c != '\n') { if (line.size() < 1024) line.push_back(char(c)); continue; }
    if (line == "/terms") Serial.println(voiceNotice);
    else if (line == "/imu") imu = !imu;
    else if (!line.empty()) { show("USB", "よみあげ"); say(line); acted = true; }
    line.clear();
    break;
  }
  if (acted) { delay(600); idle(); }  // スピーカーの揺れで振りを拾い直さないための間
  delay(5);
}
