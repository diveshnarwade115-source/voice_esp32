// Standalone voice control: ESP32-S3 N16R8 + INMP441. No computer needed.
// Say "Hi ESP", then a command. Needs "esp32 by Espressif" core 3.3 or newer.
#include <Arduino.h>
#include <ESP_I2S.h>
#include <ESP_SR.h>
#include "commands.h"
#if __has_include("clips.h")
#include "clips.h"
#define HAVE_CLIPS 1
#endif


const int RELAY_PIN[8] = {8, 9, 10, 11, 12, 13, 14, 17};   // IN1..IN8
const char *LABEL[8] = {"Light 1", "Light 2", "Fan 1", "Fan 2",
                        "Tube light", "Socket 1", "Socket 2", "Spare output"};
const char *KEY[8] = {"light1", "light2", "fan1", "fan2", "tube", "socket1", "socket2", "spare"};
const bool ACTIVE_LOW = true;
const int VOLUME_SHIFT = 2;                                // 0 = loudest
bool state[8] = {false};

const int MIC_GAIN = 4;                    // raise to 16 if "Mic level" stays low
volatile int micPeak = 0;

// Microphone that amplifies the sound before speech recognition gets it
class LoudMic : public I2SClass {
  float dc = 0;
public:
  size_t readBytes(char *buffer, size_t size) override {
    size_t got = I2SClass::readBytes(buffer, size);
    int16_t *p = (int16_t *)buffer;
    for (size_t i = 0; i < got / 2; i++) {
      dc += (p[i] - dc) / 256;               // remove the mic's constant offset
      int v = constrain((int)((p[i] - dc) * MIC_GAIN), -32768, 32767);
      p[i] = v;
      if (abs(v) > micPeak) micPeak = abs(v);
    }
    return got;
  }
};

LoudMic mic;
I2SClass amp;

// command_id is the position in this list
static const sr_cmd_t sr_commands[] = {
  {0, "turn on light one", "TkN nN LiT WcN"},
  {1, "turn off light one", "TkN eF LiT WcN"},
  {2, "turn on light two", "TkN nN LiT To"},
  {3, "turn off light two", "TkN eF LiT To"},
  {4, "turn on fan one", "TkN nN FaN WcN"},
  {5, "turn off fan one", "TkN eF FaN WcN"},
  {6, "turn on fan two", "TkN nN FaN To"},
  {7, "turn off fan two", "TkN eF FaN To"},
  {8, "turn on tube light", "TkN nN ToB LiT"},
  {9, "turn off tube light", "TkN eF ToB LiT"},
  {10, "turn on socket one", "TkN nN SnKcT WcN"},
  {11, "turn off socket one", "TkN eF SnKcT WcN"},
  {12, "turn on socket two", "TkN nN SnKcT To"},
  {13, "turn off socket two", "TkN eF SnKcT To"},
  {14, "turn on spare", "TkN nN SPfR"},
  {15, "turn off spare", "TkN eF SPfR"},
  {16, "turn on light", "TkN nN LiT"},
  {17, "turn off light", "TkN eF LiT"},
  {18, "turn on all lights", "TkN nN eL LiTS"},
  {19, "turn off all lights", "TkN eF eL LiTS"},
  {20, "turn on all fans", "TkN nN eL FaNZ"},
  {21, "turn off all fans", "TkN eF eL FaNZ"},
  {22, "turn on all sockets", "TkN nN eL SnKcTS"},
  {23, "turn off all sockets", "TkN eF eL SnKcTS"},
  {24, "turn on everything", "TkN nN fVRmvgl"},
  {25, "turn off everything", "TkN eF fVRmvgl"},
};
const int COMMANDS = sizeof(sr_commands) / sizeof(sr_cmd_t);

void setRelay(int i, bool on) {
  digitalWrite(RELAY_PIN[i], on == ACTIVE_LOW ? LOW : HIGH);
  state[i] = on;
}

void playSamples(const int16_t *data, size_t samples, uint32_t rate) {
  amp.setPins(15, 16, 7, -1);                              // BCLK, LRC, DIN
  if (!amp.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_MONO, I2S_STD_SLOT_BOTH)) {
    Serial.println("Speaker error");
    return;
  }
  int16_t buf[256];
  for (size_t i = 0; i < samples;) {
    size_t n = 0;
    while (n < 256 && i < samples) buf[n++] = data[i++] >> VOLUME_SHIFT;
    amp.write((const uint8_t *)buf, n * 2);
  }
  memset(buf, 0, sizeof(buf));
  for (int k = 0; k < 16; k++) amp.write((const uint8_t *)buf, sizeof(buf));
  delay(100);
  amp.end();
}

void beep() {                                              // "I'm listening"
  static int16_t tone1k[6400];
  for (int i = 0; i < 6400; i++) tone1k[i] = (i / 8) % 2 ? 8000 : -8000;
  playSamples(tone1k, 6400, 16000);
}

void say(const String &clip, const String &text) {
  Serial.println(text);
#ifdef HAVE_CLIPS
  for (const Clip &c : CLIPS)
    if (clip == c.name) { playSamples(c.data, c.samples, c.rate); return; }
#endif
  beep();
}

void execute(const char *text) {
  Command c = parseCommand(text);
  if (!c.ok) {
    say("sorry", "Sorry, I didn't understand.");
    return;
  }
  int count = 0, last = 0;
  for (int i = 0; i < 8; i++)
    if (c.mask & (1 << i)) { setRelay(i, c.on); count++; last = i; }

  String word = c.on ? "ON" : "OFF", suffix = c.on ? "_on" : "_off";
  if (count == 1) {
    say(KEY[last] + suffix, String(LABEL[last]) + " turned " + word + ".");
  } else {
    String group = c.mask == 0x13 ? "lights" : c.mask == 0x0C ? "fans" : c.mask == 0x60 ? "sockets" : "all";
    say(group + suffix, group + " turned " + word + ".");
  }
}

bool gotCommand = false;                   // since the last "Hi ESP"

void onSrEvent(sr_event_t event, int command_id, int phrase_id) {
  switch (event) {
    case SR_EVENT_WAKEWORD:
      ESP_SR.setMode(SR_MODE_OFF);
      gotCommand = false;
      Serial.println("Yes? Say a command.");
      beep();
      ESP_SR.setMode(SR_MODE_COMMAND);
      break;
    case SR_EVENT_COMMAND:
      gotCommand = true;
      if (command_id >= 0 && command_id < COMMANDS) execute(sr_commands[command_id].str);
      ESP_SR.setMode(SR_MODE_COMMAND);                     // ready for another
      break;
    case SR_EVENT_TIMEOUT:
      if (!gotCommand) say("sorry", "Sorry, I didn't understand.");
      else { beep(); beep(); }                             // going to sleep
      Serial.println("Say \"Hi ESP\" again.");
      ESP_SR.setMode(SR_MODE_WAKEWORD);
      break;
    default:
      break;
  }
}

void setup() {
  for (int i = 0; i < 8; i++) {                            // all relays OFF first
    pinMode(RELAY_PIN[i], ACTIVE_LOW ? OUTPUT_OPEN_DRAIN : OUTPUT);
    setRelay(i, false);
  }
  Serial.begin(115200);

  mic.setPins(5, 4, -1, 6);                                // SCK, WS, -, SD
  mic.setTimeout(1000);
  if (!mic.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT) ||
      !mic.configureRX(16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_RX_TRANSFORM_32_TO_16)) {
    Serial.println("Mic error");
    return;
  }
  ESP_SR.onEvent(onSrEvent);
  if (!ESP_SR.begin(mic, sr_commands, COMMANDS, SR_CHANNELS_MONO, SR_MODE_WAKEWORD, "MNN")) {
    Serial.println("Speech engine failed: check PSRAM and Partition Scheme");
    return;
  }
  beep();                                                  // power-on sound
  Serial.println("READY. Say \"Hi ESP\".");
}

void loop() {
  delay(1000);
  Serial.printf("Mic level: %d\n", (int)micPeak);   // loudest sound in the last second
  micPeak = 0;
}
