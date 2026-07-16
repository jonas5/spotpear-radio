#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Audio.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <SPI.h>
#include <ArduinoJson.h>

TFT_eSPI tft = TFT_eSPI();

#define I2S_BCLK   15
#define I2S_LRCK   16
#define I2S_DOUT   7

#define AP_SSID    "spotpear-radio"
#define AP_PASS    "12345678"
#define MAX_STATIONS 50
#define MAX_VOL 30

Audio audio;
WebServer server(80);
Preferences prefs;

struct station_t {
  String name;
  String url;
};

station_t stations[MAX_STATIONS];
int stationCount = 0;

static const station_t defaultStations[] = {
  { "NRK mP3",                "https://cdn0-47115-liveicecast0.dna.contentdelivery.net/mp3_mp3_l" },
  { "NRK P3",                 "https://cdn0-47115-liveicecast0.dna.contentdelivery.net/p3_mp3_l" },
  { "NRK P1",                 "https://cdn0-47115-liveicecast0.dna.contentdelivery.net/p1_mp3_l" },
  { "NRK Jazz",               "https://cdn0-47115-liveicecast0.dna.contentdelivery.net/jazz_mp3_l" },
  { "NRK Klassisk",           "https://cdn0-47115-liveicecast0.dna.contentdelivery.net/klassisk_mp3_l" },
  { "NRK Alltid Nyheter",     "https://cdn0-47115-liveicecast0.dna.contentdelivery.net/nyheter_mp3_l" },
  { "P4 Lyden av Norge",      "https://p4.p4groupaudio.com/P04_MM" },
  { "P5 Hits",                "https://p4.p4groupaudio.com/P05_MM" },
  { "P6 Rock",                "https://p4.p4groupaudio.com/P06_MM" },
  { "P7 Klem",                "https://p4.p4groupaudio.com/P07_MM" },
  { "P9 Retro",               "https://p4.p4groupaudio.com/P09_MM" },
  { "P10 Country",            "https://p4.p4groupaudio.com/P10_MM" },
  { "P11 Bandit",             "https://p4.p4groupaudio.com/P11_MM" },
  { "NRJ Norge",              "https://p4.p4groupaudio.com/NRJ_MM" },
  { "Radio Norge",            "http://tx-bauerno.sharp-stream.com/http_live.php?i=radionorge_no_mp3" },
  { "Radio Rock",             "http://tx-bauerno.sharp-stream.com/http_live.php?i=radiorock_no_mp3" },
  { "Radio Topp 40",          "http://tx-bauerno.sharp-stream.com/http_live.php?i=top40_no_mp3" },
  { "Radio Vinyl",            "http://tx-bauerno.sharp-stream.com/http_live.php?i=vinyl_no_mp3" },
  { "Kiss Norge",             "http://tx-bauerno.sharp-stream.com/http_live.php?i=kiss_no_mp3" },
  { "Kisstory",               "http://tx-bauerno.sharp-stream.com/http_live.php?i=kisstory_no_mp3" },
  { "RTÉ Radio 1",            "https://icecast.rte.ie/radio1" },
  { "RTÉ 2fm",                "https://icecast.rte.ie/2fm" },
  { "RTÉ Lyric FM",           "https://icecast.rte.ie/lyric" },
  { "RTÉ RnaG",               "https://icecast.rte.ie/rnag" },
  { "Today FM",               "https://live-bauerie.sharp-stream.com/TDAAC" },
  { "Newstalk",               "https://live-bauerie.sharp-stream.com/NTAAC" },
  { "Spin 1038",              "https://live-bauerie.sharp-stream.com/SP" },
  { "FM104",                  "https://wg.cdn.tibus.net/fm104MP3128" },
  { "98FM",                   "https://edge.audioxi.com/98" },
  { "iRadio",                 "https://live-bauerie.sharp-stream.com/IRADNW" },
  { "Beat 102-103",           "https://live-bauerie.sharp-stream.com/BEAT" },
  { "Cork's 96FM",            "http://wg.cdn.tibus.net/96fmmp3128" },
  { "Red FM",                 "https://live-bauerie.sharp-stream.com/REDAAC" },
  { "Live 95",                "https://wg.cdn.tibus.net/Live95fmaac128" },
  { "WLR FM",                 "http://wg.cdn.tibus.net/wlrmp3128" },
  { "Radio Nova",             "https://playerservices.streamtheworld.com/api/livestream-redirect/RADIONOVA.mp3" },
  { "LMFM",                   "http://wg.cdn.tibus.net/LMFMmp3128" },
  { "East Coast FM",          "https://playerservices.streamtheworld.com/api/livestream-redirect/EAST_COAST_FM.mp3" },
  { "South East Radio",       "https://playerservices.streamtheworld.com/api/livestream-redirect/SOUTH_EAST_RADIOAAC.aac" },
  { "Midlands 103",           "https://playerservices.streamtheworld.com/api/livestream-redirect/MIDLANDS_103.mp3" },
  { "Shannonside FM",         "https://playerservices.streamtheworld.com/api/livestream-redirect/SHANNONSIDE.mp3" },
  { "Highland Radio",         "https://playerservices.streamtheworld.com/api/livestream-redirect/HIGHLAND_RADIO.mp3" },
  { "Ocean FM",               "https://edge4.audioxi.com/OCEANSAAC" },
  { "Galway Bay FM",          "https://wg.cdn.tibus.net/galwaybay.mp3" },
  { "Classic Hits",           "http://sirius.shoutca.st:8166/stream" },
  { "Sunshine 106.8",         "https://playerservices.streamtheworld.com/api/livestream-redirect/SUNSHINE_106_8.mp3" },
  { "Radio Kerry",            "https://playerservices.streamtheworld.com/api/livestream-redirect/RADIO_KERRY.mp3" },
  { "Clare FM",               "https://playerservices.streamtheworld.com/api/livestream-redirect/CLARE_FM.mp3" },
  { "KCLR",                   "http://216.119.152.213:8007/stream.mp3" },
  { "Dublin's Q102",          "https://wg.cdn.tibus.net/q102MP3128" },
  { "BBC Radio 1",            "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_one&bitrate=96000" },
  { "BBC Radio 2",            "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_two&bitrate=96000" },
  { "BBC Radio 3",            "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_three&bitrate=96000" },
  { "BBC Radio 4",            "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_fourfm&bitrate=96000" },
  { "BBC Radio 4 Extra",      "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_four_extra&bitrate=96000" },
  { "BBC Radio 5 Live",       "http://lstn.lv/bbcradio.m3u8?station=bbc_radio_five_live&bitrate=96000" },
  { "BBC Radio 6 Music",      "http://lstn.lv/bbcradio.m3u8?station=bbc_6music&bitrate=96000" },
  { "BBC Radio 1Xtra",        "http://lstn.lv/bbcradio.m3u8?station=bbc_1xtra&bitrate=96000" },
  { "BBC World Service",      "http://lstn.lv/bbcradio.m3u8?station=bbc_world_service&bitrate=96000" },
};
#define NUM_DEFAULT_STATIONS (sizeof(defaultStations) / sizeof(defaultStations[0]))

int currentStation = 0;
int currentVolume = 15;
bool isPlaying = false;
String currentTrack = "";
bool pendingUnmute = false;
uint32_t pendingUnmuteAt = 0;
unsigned long channelSwitchStart = 0;
bool isFadingIn = false;
int fadeStartVolume = 0;
int fadeTargetVolume = MAX_VOL;
float eqBass = 0, eqMid = 0, eqTreble = 0;
TaskHandle_t webTaskHandle = NULL;
void webServerTask(void *param);
String lastConnectionError = "";
unsigned long lastErrorTime = 0;
int pendingStationIdx = -1;
bool pendingStationChange = false;
unsigned long pendingStationStart = 0;

int lcdStation = -1;
String lcdTrack = "";
unsigned long lcdLastUpdate = 0;
bool lcdNeedsRedraw = true;

void applyEQ() { audio.setTone(eqBass, eqMid, eqTreble); }

void loadEQ() {
  prefs.begin("radio", false);
  eqBass = prefs.getFloat("eqBass", 0);
  eqMid = prefs.getFloat("eqMid", 0);
  eqTreble = prefs.getFloat("eqTreble", 0);
  prefs.end();
}

void saveEQ() {
  prefs.begin("radio", false);
  prefs.putFloat("eqBass", eqBass);
  prefs.putFloat("eqMid", eqMid);
  prefs.putFloat("eqTreble", eqTreble);
  prefs.end();
}

#define STATIONS_VER 2

void loadStations() {
  prefs.begin("radio", false);
  int ver = prefs.getInt("stationsVer", -1);
  String data = prefs.getString("stations", "");
  prefs.end();
  if (ver != STATIONS_VER) {
    prefs.begin("radio", false);
    prefs.putInt("stationsVer", STATIONS_VER);
    prefs.end();
    data = "";
  }
  if (data.length() == 0) {
    for (int i = 0; i < NUM_DEFAULT_STATIONS && i < MAX_STATIONS; i++) {
      stations[i] = defaultStations[i];
    }
    stationCount = NUM_DEFAULT_STATIONS;
    saveStations();
    return;
  }
  stationCount = 0;
  int pos = 0;
  while (pos < data.length() && stationCount < MAX_STATIONS) {
    int nl1 = data.indexOf('\n', pos);
    if (nl1 < 0) break;
    String name = data.substring(pos, nl1);
    int nl2 = data.indexOf('\n', nl1 + 1);
    if (nl2 < 0) {
      String url = data.substring(nl1 + 1);
      if (url.length() > 0) { stations[stationCount].name = name; stations[stationCount].url = url; stationCount++; }
      break;
    }
    String url = data.substring(nl1 + 1, nl2);
    stations[stationCount].name = name; stations[stationCount].url = url; stationCount++;
    pos = nl2 + 1;
  }
}

void saveStations() {
  String data;
  for (int i = 0; i < stationCount; i++) data += stations[i].name + "\n" + stations[i].url + "\n";
  prefs.begin("radio", false);
  prefs.putString("stations", data);
  prefs.end();
}

void audio_callback(Audio::msg_t evt) {
  if (evt.e == Audio::evt_info && evt.msg) return;
  switch (evt.e) {
    case Audio::evt_log:             Serial.printf("[LOG] %s\n", evt.msg); break;
    case Audio::evt_name:
      Serial.printf("[STATION] %s\n", evt.msg);
      if (pendingUnmute) { pendingUnmute = false; audio.setMute(false); }
      break;
    case Audio::evt_streamtitle:
      currentTrack = evt.msg;
      Serial.printf("[TRACK] %s\n", evt.msg);
      if (pendingUnmute) { pendingUnmute = false; audio.setMute(false); }
      break;
    case Audio::evt_bitrate:         Serial.printf("[BITRATE] %s\n", evt.msg); break;
    case Audio::evt_icydescription:  Serial.printf("[ICY] %s\n", evt.msg); break;
    case Audio::evt_eof:             Serial.println("[EOF] End of stream"); break;
    default: break;
  }
}

String escapeJson(String s) {
  s.replace("\\", "\\\\");
  s.replace("\"", "\\\"");
  s.replace("\n", "\\n");
  s.replace("\r", "\\r");
  s.replace("\t", "\\t");
  return s;
}

void requestStationSwitch(int idx) {
  pendingStationIdx = idx;
  pendingStationChange = true;
  pendingStationStart = millis();
}

void processPendingStationChange() {
  if (!pendingStationChange) return;
  if (millis() - pendingStationStart < 100) return;
  int idx = pendingStationIdx;
  pendingStationChange = false;
  if (idx < 0 || idx >= stationCount) idx = 0;
  currentStation = idx;
  lastConnectionError = "";
  Serial.printf("\n=== SWITCHING to '%s' ===\n", stations[idx].name.c_str());
  audio.setMute(true);
  delay(5);
  if (isPlaying) { isFadingIn = false; }
  audio.stopSong();
  delay(5);
  applyEQ();
  bool ok = audio.connecttohost(stations[idx].url.c_str());
  isPlaying = ok;
  if (ok) {
    channelSwitchStart = millis();
    isFadingIn = true;
    pendingUnmute = true;
    pendingUnmuteAt = channelSwitchStart + 5000;
  } else {
    audio.setMute(false);
    lastConnectionError = stations[idx].name + ": Connection failed";
    lastErrorTime = millis();
  }
}

static const uint16_t COL_BG     = 0x0841;
static const uint16_t COL_DIAL   = 0xCE79;
static const uint16_t COL_ACCENT = 0xFD20;
static const uint16_t COL_TEXT   = 0xFFFF;
static const uint16_t COL_MUTED  = 0x8C71;
static const uint16_t COL_VU_LOW = 0x05E0;
static const uint16_t COL_VU_MID = 0xFEA0;
static const uint16_t COL_VU_HI  = 0xF800;

void drawDialBackground() {
  tft.fillScreen(TFT_BLACK);
  int cx = 120, cy = 120, r = 118;

  for (int rad = r; rad > 15; rad -= 2) {
    uint8_t v = map(rad, 15, r, 30, 80);
    tft.drawCircle(cx, cy, rad, tft.color565(v, v, v));
  }
  tft.fillCircle(cx, cy, r - 18, TFT_BLACK);

  for (int a = 0; a < 360; a += 6) {
    float rad = a * 3.14159 / 180.0;
    int x1 = cx + (r - 4) * cos(rad), y1 = cy + (r - 4) * sin(rad);
    int x2 = cx + (r - (a % 30 == 0 ? 16 : 10)) * cos(rad), y2 = cy + (r - (a % 30 == 0 ? 16 : 10)) * sin(rad);
    tft.drawLine(x1, y1, x2, y2, (a % 30 == 0) ? COL_DIAL : COL_MUTED);
  }

  tft.drawCircle(cx, cy, 2, COL_ACCENT);
}

void displayInit() {
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  delay(50);
  drawDialBackground();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(COL_TEXT, TFT_BLACK);
}

void displayStation() {
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(COL_DIAL, TFT_BLACK);
  tft.drawString(stations[currentStation].name, 120, 60, 4);
}

void displayTrack() {
  char buf[64];
  if (currentTrack.length() > 0) {
    currentTrack.toCharArray(buf, sizeof(buf));
  } else {
    snprintf(buf, sizeof(buf), "Vol: %d", currentVolume);
  }
  tft.setTextColor(COL_MUTED, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(buf, 120, 90, 2);
}

void displayVolume() {
  tft.fillRect(30, 180, 180, 12, TFT_BLACK);
  int w = map(currentVolume, 0, MAX_VOL, 0, 178);
  tft.drawRect(29, 179, 182, 14, COL_MUTED);
  tft.fillRect(31, 181, w, 10, COL_ACCENT);
  char buf[16];
  snprintf(buf, sizeof(buf), "%d", currentVolume);
  tft.setTextColor(COL_TEXT, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString(buf, 120, 205, 2);
}

void displayVUMeter() {
  int bars = 20;
  int cx = 120, cy = 140;
  int inner = 20, outer = 45;

  for (int i = 0; i < bars; i++) {
    float a1 = (180.0 / bars * i - 90) * 3.14159 / 180.0;
    float a2 = (180.0 / bars * (i + 1) - 90) * 3.14159 / 180.0;
    int x1 = cx + inner * cos(a1), y1 = cy + inner * sin(a1);
    int x2 = cx + inner * cos(a2), y2 = cy + inner * sin(a2);
    int x3 = cx + outer * cos(a1), y3 = cy + outer * sin(a1);
    int x4 = cx + outer * cos(a2), y4 = cy + outer * sin(a2);

    int16_t v[4] = {0};
    for (int s = 0; s < 4; s++) v[s] = random(50, 255) * (float)audio.getSpectrumBand(i % 5) / 255.0;
    uint8_t avg = 0;
    for (int s = 0; s < 4; s++) avg = max(avg, (uint8_t)v[s]);
    avg = constrain(avg, 0, 255);

    uint16_t col;
    if (avg < 80) col = tft.color565(0, map(avg, 0, 80, 10, 60), 0);
    else if (avg < 160) col = tft.color565(map(avg, 80, 160, 20, 255), map(avg, 80, 160, 60, 200), 0);
    else col = tft.color565(255, map(avg, 160, 255, 200, 20), 0);

    int dx1 = x1 - cx, dy1 = y1 - cy;
    int dx2 = x2 - cx, dy2 = y2 - cy;
    float intensity = (float)avg / 255.0;
    int r1 = inner + (outer - inner) * intensity;
    int rx1 = cx + r1 * cos(a1), ry1 = cy + r1 * sin(a1);
    int rx2 = cx + r1 * cos(a2), ry2 = cy + r1 * sin(a2);

    tft.fillTriangle(cx, cy, rx1, ry1, rx2, ry2, col);
  }
}

void displayUpdate() {
  if (lcdStation != currentStation) {
    lcdStation = currentStation;
    lcdNeedsRedraw = true;
  }
  if (lcdTrack != currentTrack) {
    lcdTrack = currentTrack;
    lcdNeedsRedraw = true;
  }

  if (lcdNeedsRedraw) {
    drawDialBackground();
    displayStation();
    displayTrack();
    displayVolume();
    lcdNeedsRedraw = false;
  }

  if (isPlaying && millis() - lcdLastUpdate > 100) {
    tft.setTextDatum(MC_DATUM);
    displayVUMeter();
    displayVolume();
    lcdLastUpdate = millis();
  }
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html><html><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Spotpear Radio</title>
<style>
@import url('https://fonts.googleapis.com/css2?family=Playfair+Display:wght@700&family=DM+Serif+Display&display=swap');
*{margin:0;padding:0;box-sizing:border-box}
body{
  background:radial-gradient(ellipse at center,#3a2414 0%,#1a0f07 100%);
  min-height:100vh;display:flex;align-items:center;justify-content:center;
  font-family:'DM Serif Display',Georgia,serif;padding:12px
}
.radio-cabinet{
  max-width:380px;width:100%;
  background:linear-gradient(145deg,#5c3a1e,#3d2310);
  border-radius:28px 28px 20px 20px;
  padding:18px 16px 14px;
  box-shadow:
    0 12px 40px rgba(0,0,0,.7),
    inset 0 1px 0 rgba(255,200,120,.2),
    inset 0 -2px 0 rgba(0,0,0,.4);
  border:2px solid #2a1608;
  position:relative
}
.radio-cabinet::before{
  content:'';position:absolute;inset:4px;
  border-radius:24px 24px 16px 16px;
  border:1px solid rgba(200,150,80,.15);
  pointer-events:none
}
.badge{
  text-align:center;font-size:11px;letter-spacing:4px;
  color:#a07840;text-transform:uppercase;margin-bottom:4px;
  font-family:Georgia,serif;text-shadow:0 1px 2px rgba(0,0,0,.5)
}
h1{
  text-align:center;font-family:'Playfair Display',Georgia,serif;
  font-size:20px;color:#e8c878;padding:4px 0 6px;
  text-shadow:0 2px 4px rgba(0,0,0,.6),0 0 20px rgba(200,160,60,.15);
  letter-spacing:2px;border-bottom:1px solid rgba(200,160,80,.2);
  margin-bottom:8px
}
.dial-panel{
  background:linear-gradient(180deg,#1c1208,#2a1a0a);
  border-radius:12px;padding:12px 10px;margin-bottom:8px;
  border:2px solid #6b4a20;
  box-shadow:inset 0 2px 8px rgba(0,0,0,.6),0 2px 4px rgba(0,0,0,.4);
  position:relative;overflow:hidden
}
.dial-panel::after{
  content:'';position:absolute;top:0;left:0;right:0;height:1px;
  background:rgba(200,160,80,.15)
}
.freq-label{
  text-align:center;font-size:9px;letter-spacing:3px;
  color:#6a5a3a;text-transform:uppercase;margin-bottom:4px
}
.buffer-track{
  height:4px;border-radius:2px;margin:6px 0 2px;
  background:#1a0e04;overflow:hidden;
  box-shadow:inset 0 1px 2px rgba(0,0,0,.4)
}
.buffer-fill{
  height:100%;width:0%;border-radius:2px;
  background:linear-gradient(90deg,#8a6020,#d4a850);
  transition:width .5s ease
}
.buffer-pct{
  text-align:right;font-size:8px;color:#6a5a3a;
  letter-spacing:1px;margin-top:1px;font-family:Georgia,serif
}
.status{
  text-align:center;font-family:'Playfair Display',Georgia,serif;
  font-size:18px;color:#f0d890;padding:2px 0 6px;
  text-shadow:0 0 12px rgba(200,160,60,.15);
  letter-spacing:1px;min-height:28px;
  white-space:nowrap;overflow:hidden;text-overflow:ellipsis
}
.track{
  text-align:center;font-size:11px;color:#b89860;
  padding:2px 0;margin:4px 0 0;
  height:16px;line-height:16px;overflow:hidden;font-family:Georgia,serif;
  white-space:nowrap
}
.error{text-align:center;color:#d06050;font-size:11px;min-height:16px;padding:2px;font-style:italic}
.grille{
  background:radial-gradient(circle at center,#4a3018 0%,#2a1a0a 70%,#1a0e04 100%);
  border-radius:50%;width:160px;height:160px;
  margin:6px auto 8px;position:relative;overflow:hidden;
  box-shadow:inset 0 4px 20px rgba(0,0,0,.6),0 2px 8px rgba(0,0,0,.4);
  border:3px solid #5a3a1a
}
.grille::before{
  content:'';position:absolute;inset:0;
  background:
    repeating-conic-gradient(rgba(0,0,0,.3) 0%,transparent .4%,transparent 2%,rgba(0,0,0,.3) 2.4%),
    repeating-conic-gradient(rgba(0,0,0,.3) 0%,transparent .4%,transparent 2%,rgba(0,0,0,.3) 2.4%);
  background-size:100% 100%,100% 100%;
  mask:radial-gradient(circle at center,#000 0%,transparent 70%);
  -webkit-mask:radial-gradient(circle at center,#000 0%,transparent 70%);
  transform:rotate(22.5deg)
}
.grille::after{
  content:'';position:absolute;inset:0;
  background:radial-gradient(circle at 30% 30%,rgba(200,150,60,.06) 0%,transparent 50%),
    radial-gradient(circle at 70% 70%,rgba(0,0,0,.2) 0%,transparent 50%);
  border-radius:50%
}
.grille-inner{
  position:absolute;inset:8px;border-radius:50%;
  border:2px solid rgba(80,60,30,.4);
  box-shadow:inset 0 0 20px rgba(0,0,0,.3)
}
#spectrum{position:absolute;inset:4px;width:152px;height:152px;z-index:2;border-radius:50%;opacity:.85}
.control-group{margin:6px 0}
.control-label{
  display:flex;justify-content:space-between;align-items:baseline;
  font-size:12px;color:#c8a860;padding:0 4px 2px;letter-spacing:1px
}
.control-label span{color:#a08040;font-size:11px}
.knob-track{
  -webkit-appearance:none;appearance:none;
  width:100%;height:6px;border-radius:3px;
  background:linear-gradient(90deg,#1a0e04,#4a3018,#1a0e04);
  outline:none;box-shadow:inset 0 1px 3px rgba(0,0,0,.6);
  margin:6px 0
}
.knob-track::-webkit-slider-thumb{
  -webkit-appearance:none;appearance:none;
  width:24px;height:24px;border-radius:50%;
  background:radial-gradient(circle at 35% 35%,#d4a850,#8a6020);
  cursor:pointer;
  box-shadow:
    0 2px 6px rgba(0,0,0,.5),
    inset 0 2px 4px rgba(255,200,100,.4),
    inset 0 -2px 4px rgba(0,0,0,.3);
  border:2px solid #6a4820;
  transition:box-shadow .15s
}
.knob-track::-webkit-slider-thumb:hover{box-shadow:0 0 12px rgba(200,160,60,.3),0 2px 6px rgba(0,0,0,.5),inset 0 2px 4px rgba(255,200,100,.4),inset 0 -2px 4px rgba(0,0,0,.3)}
.knob-track::-moz-range-thumb{
  width:22px;height:22px;border-radius:50%;
  background:radial-gradient(circle at 35% 35%,#d4a850,#8a6020);
  cursor:pointer;border:2px solid #6a4820;
  box-shadow:0 2px 6px rgba(0,0,0,.5),inset 0 2px 4px rgba(255,200,100,.4)
}
select.tuning{
  width:100%;padding:10px;
  background:linear-gradient(180deg,#2a1a0a,#1a0e04);
  color:#e0c070;border:2px solid #6b4a20;
  border-radius:10px;font-size:14px;font-family:Georgia,serif;
  cursor:pointer;outline:none;
  box-shadow:inset 0 2px 6px rgba(0,0,0,.4),0 2px 4px rgba(0,0,0,.3);
  letter-spacing:1px
}
select.tuning:focus{border-color:#9a7a40;box-shadow:inset 0 2px 6px rgba(0,0,0,.4),0 0 10px rgba(200,160,60,.15)}
select.tuning option{background:#2a1a0a;color:#e0c070}
.btn-row{display:flex;gap:6px;margin:8px 0}
.btn-row button{
  flex:1;padding:10px;border:none;border-radius:10px;
  cursor:pointer;font-weight:bold;font-size:13px;
  font-family:'DM Serif Display',Georgia,serif;letter-spacing:1px;
  transition:all .15s
}
.btn-play{
  background:linear-gradient(180deg,#d4a850,#8a6020);
  color:#1a0e04;text-shadow:0 1px 0 rgba(255,200,100,.3);
  box-shadow:0 3px 8px rgba(0,0,0,.4),inset 0 1px 0 rgba(255,200,100,.3)
}
.btn-play:hover{background:linear-gradient(180deg,#e0b860,#9a6a28);transform:translateY(-1px);box-shadow:0 4px 12px rgba(0,0,0,.5),inset 0 1px 0 rgba(255,200,100,.3)}
.btn-play:active{transform:translateY(0)}
.btn-list{
  background:linear-gradient(180deg,#4a3820,#2a1a0a);
  color:#c8a860;text-shadow:0 1px 0 rgba(0,0,0,.3);
  box-shadow:0 2px 6px rgba(0,0,0,.4),inset 0 1px 0 rgba(200,150,60,.1)
}
.btn-list:hover{background:linear-gradient(180deg,#5a4830,#3a2a1a);transform:translateY(-1px)}
.footer{
  display:flex;justify-content:center;gap:12px;
  padding:6px 0 2px;font-size:11px;font-family:Georgia,serif
}
.footer a{color:#8a6a30;text-decoration:none;letter-spacing:1px;transition:color .15s}
.footer a:hover{color:#c8a860}
#uptime{text-align:center;font-size:10px;color:#6a5a3a;padding:2px 0;font-family:Georgia,serif}
</style>
</head><body>
<div class="radio-cabinet">
<div class="badge">✦ Frequency Modulator ✦</div>
<h1>VINTAGE RADIO</h1>
<div class="dial-panel">
<div class="freq-label">— TUNING —</div>
<div class="status" id="status">)rawliteral";
  html += isPlaying ? stations[currentStation].name : "—";
  html += R"rawliteral(</div>
<div class="track" id="track">)rawliteral";
  html += currentTrack.length() ? currentTrack : "—";
  html += R"rawliteral(</div>
<div class="buffer-track"><div class="buffer-fill" id="bufferFill"></div></div>
<div class="buffer-pct" id="bufferPct">0%</div>
</div>
<div class="error" id="error"></div>
<div class="grille"><canvas id="spectrum" width="154" height="154"></canvas><div class="grille-inner"></div></div>
<div class="control-group">
<label class="control-label">TUNING <span id="volLabel">Vol )rawliteral";
  html += String(currentVolume);
  html += R"rawliteral(</span></label>
<select class="tuning" id="station" onchange="play(this.value)">)rawliteral";
  for (int i = 0; i < stationCount; i++) {
    html += "<option value=\"" + String(i) + "\"";
    if (i == currentStation) html += " selected";
    html += ">" + stations[i].name + "</option>";
  }
  html += R"rawliteral(</select>
</div>
<div class="control-group">
<label class="control-label">VOLUME <span>)rawliteral";
  html += String(currentVolume);
  html += R"rawliteral(</span></label>
<input class="knob-track" type="range" min="0" max=")rawliteral";
  html += String(MAX_VOL);
  html += R"rawliteral(" value=")rawliteral";
  html += String(currentVolume);
  html += R"rawliteral(" oninput="vol(this.value)">
</div>
<div class="control-group">
<label class="control-label">BASS <span class="eqv" id="bassLabel">)rawliteral";
  html += String(eqBass, 1);
  html += R"rawliteral( dB</span></label>
    <input class="knob-track" id="bass" type="range" min="-12" max="12" value=")rawliteral";
  html += String(eqBass, 1);
  html += R"rawliteral(" step="1" oninput="setEq(this.value,document.getElementById('mid').value,document.getElementById('treble').value)">
</div>
<div class="control-group">
<label class="control-label">MID <span class="eqv" id="midLabel">)rawliteral";
  html += String(eqMid, 1);
  html += R"rawliteral( dB</span></label>
    <input class="knob-track" id="mid" type="range" min="-12" max="12" value=")rawliteral";
  html += String(eqMid, 1);
  html += R"rawliteral(" step="1" oninput="setEq(document.getElementById('bass').value,this.value,document.getElementById('treble').value)">
</div>
<div class="control-group">
<label class="control-label">TREBLE <span class="eqv" id="trebleLabel">)rawliteral";
  html += String(eqTreble, 1);
  html += R"rawliteral( dB</span></label>
    <input class="knob-track" id="treble" type="range" min="-12" max="12" value=")rawliteral";
  html += String(eqTreble, 1);
  html += R"rawliteral(" step="1" oninput="setEq(document.getElementById('bass').value,this.value,document.getElementById('treble').value)">
</div>
<div class="btn-row">
<button class="btn-play" onclick="play(document.getElementById('station').value)">⏵ Play</button>
<button class="btn-list" onclick="location.href='/stations'">✦ Stations</button>
</div>
<div class="footer">
<a href="/wifi">WiFi</a>
<a href="/stations">Stations</a>
<a href="javascript:fetch('/reboot')">Reboot</a>
</div>
<p id="uptime"></p>
</div>
<script>
function play(i){fetch('/play?idx='+i)}
function vol(v){fetch('/vol?v='+v);document.getElementById('volLabel').textContent='Vol '+v}
function setEq(b,m,t){fetch('/eq?bass='+b+'&mid='+m+'&treble='+t);document.getElementById('bassLabel').textContent=b+' dB';document.getElementById('midLabel').textContent=m+' dB';document.getElementById('trebleLabel').textContent=t+' dB'}
function drawSpectrum(bands){
  var c=document.getElementById('spectrum');
  if(!c)return;
  var ctx=c.getContext('2d'),w=c.width,h=c.height;
  ctx.clearRect(0,0,w,h);
  if(!bands||!bands.length)return;
  var cx=w/2,cy=h/2,r=36,n=bands.length,barW=12,gap=4;
  var startA=-Math.PI/2-((n-1)*(barW+gap))/(2*r);
  for(var i=0;i<n;i++){
    var v=Math.min(255,Math.max(0,bands[i]))/255;
    var hh=v*50+10;
    var a=startA+i*(barW+gap)/r;
    var x1=cx+r*Math.cos(a),y1=cy+r*Math.sin(a);
    var x2=cx+(r+hh)*Math.cos(a),y2=cy+(r+hh)*Math.sin(a);
    var g=ctx.createRadialGradient(cx,cy,0,cx,cy,r+hh);
    if(v<.3){g.addColorStop(0,'rgba(80,180,60,'+v+')');g.addColorStop(1,'rgba(40,100,30,'+v+')')}
    else if(v<.6){g.addColorStop(0,'rgba(200,180,40,'+v+')');g.addColorStop(1,'rgba(140,120,20,'+v+')')}
    else{g.addColorStop(0,'rgba(220,80,40,'+v+')');g.addColorStop(1,'rgba(160,40,20,'+v+')')}
    ctx.beginPath();ctx.moveTo(cx,cy);ctx.lineTo(x1,y1);ctx.lineTo(x2,y2);ctx.closePath();
    ctx.fillStyle=g;ctx.fill();
  }
}
setInterval(function(){
  fetch('/api/status').then(r=>r.json()).then(d=>{
    document.getElementById('status').textContent=d.station;
    document.getElementById('track').textContent=d.track||'—';
    document.getElementById('volLabel').textContent='Vol '+d.volume;
    var sel=document.getElementById('station');
    if(sel&&sel.value!=d.currentStation)sel.value=d.currentStation;
    var pct=d.bufDisplay||0;
    var bf=document.getElementById('bufferFill');
    if(bf)bf.style.width=pct+'%';
    var bp=document.getElementById('bufferPct');
    if(bp)bp.textContent=pct+'%';
    var el=document.querySelector('.control-group:last-child .control-label span');
    if(el)el.textContent=d.volume;
    if(d.error&&Date.now()-d.errorTime<10000){document.getElementById('error').textContent='⚠ '+d.error}
    else{document.getElementById('error').textContent=''}
    ['bass','mid','treble'].forEach(function(b){var el=document.getElementById(b+'Label');if(el)el.textContent=d[b]+' dB';var sl=document.getElementById(b);if(sl&&sl.value!=d[b])sl.value=d[b]})
    drawSpectrum(d.spectrum);
  })
},1000);
setInterval(function(){
  var ts=Math.floor(Date.now()/1000);
  var h=Math.floor(ts/3600),m=Math.floor((ts%3600)/60);
  document.getElementById('uptime').textContent='Uptime: '+h+'h '+m+'m';
},10000)
</script>
</body></html>
)rawliteral";
  server.send(200, "text/html; charset=utf-8", html);
}

void handlePlay() {
  if (server.hasArg("idx")) requestStationSwitch(server.arg("idx").toInt());
  server.sendHeader("Connection", "close");
  server.send(200, "text/plain", "OK");
}

void handleVolume() {
  if (server.hasArg("v")) { currentVolume = constrain(server.arg("v").toInt(), 0, MAX_VOL); audio.setVolume(currentVolume); }
  server.send(200, "text/plain", String(currentVolume));
}

void handleEq() {
  if (server.hasArg("bass")) eqBass = constrain(server.arg("bass").toFloat(), -12.0f, 12.0f);
  if (server.hasArg("mid"))  eqMid  = constrain(server.arg("mid").toFloat(), -12.0f, 12.0f);
  if (server.hasArg("treble")) eqTreble = constrain(server.arg("treble").toFloat(), -12.0f, 12.0f);
  applyEQ();
  saveEQ();
  String json = "{\"bass\":" + String(eqBass, 1) + ",\"mid\":" + String(eqMid, 1) + ",\"treble\":" + String(eqTreble, 1) + "}";
  server.send(200, "application/json", json);
}

void handleStatus() {
  int total = audio.inBufferFilled() + audio.inBufferFree();
  int bufPct = total > 0 ? (int)((uint64_t)audio.inBufferFilled() * 100 / total) : 0;
  int bufDisplay = min(100, bufPct * 10);
  String json = "{\"station\":\"" + escapeJson(isPlaying ? "Playing: " + stations[currentStation].name : "Stopped") + "\"";
  json += ",\"volume\":" + String(currentVolume);
  json += ",\"playing\":" + String(isPlaying ? "true" : "false");
  json += ",\"track\":\"" + escapeJson(currentTrack) + "\"";
  json += ",\"error\":\"" + escapeJson(lastConnectionError) + "\"";
  json += ",\"errorTime\":" + String(lastErrorTime);
  json += ",\"bufferFilled\":" + String(audio.inBufferFilled());
  json += ",\"bufferFree\":" + String(audio.inBufferFree());
  json += ",\"bufPct\":" + String(bufPct);
  json += ",\"bufDisplay\":" + String(bufDisplay);
  json += ",\"currentStation\":" + String(currentStation);
  json += ",\"bass\":" + String(eqBass, 1);
  json += ",\"mid\":" + String(eqMid, 1);
  json += ",\"treble\":" + String(eqTreble, 1);
  json += ",\"spectrum\":[";
  for (int i = 0; i < 6; i++) {
    if (i > 0) json += ",";
    json += String(audio.getSpectrumBand(i));
  }
  json += "]";
  json += "}";
  server.send(200, "application/json", json);
}

void handleStations() {
  String html = "<!DOCTYPE html><html><head><meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>Stations</title><style>body{background:#1a0f07;color:#e0c070;font-family:Georgia,serif;padding:20px;max-width:400px;margin:auto}h1{color:#e8c878;text-align:center;border-bottom:1px solid #5a3a1a;padding-bottom:8px}.row{display:flex;gap:4px;margin:6px 0}.row input{flex:1;padding:8px;background:#1c1208;color:#e0c070;border:1px solid #4a3a1a;border-radius:4px;font-size:12px}.row button{padding:6px 10px;background:#4a3820;color:#c8a860;border:1px solid #4a3a1a;border-radius:4px;cursor:pointer}.actions{display:flex;gap:6px;margin:12px 0}.actions button{flex:1;padding:10px;background:linear-gradient(180deg,#d4a850,#8a6020);color:#1a0e04;border:none;border-radius:8px;cursor:pointer;font-weight:bold}a{color:#8a6a30;display:block;text-align:center;margin-top:12px}</style></head><body><h1>✦ Stations</h1><div id=\"list\"></div><div class=\"actions\"><button onclick=\"addRow()\">+ Add</button><button onclick=\"save()\">Save</button></div><a href=\"/\">« Back</a><script>async function load(){let r=await fetch('/stations.json'),d=await r.json(),h='';d.forEach((s,i)=>{h+='<div class=\"row\"><input class=\"nm\" value=\"'+s.name+'\"><input class=\"ul\" value=\"'+s.url+'\"><button onclick=\"this.parentElement.remove()\">×</button></div>'});document.getElementById('list').innerHTML=h}function addRow(){let d=document.getElementById('list');d.innerHTML+='<div class=\"row\"><input class=\"nm\" placeholder=\"Name\"><input class=\"ul\" placeholder=\"URL\"><button onclick=\"this.parentElement.remove()\">×</button></div>'}async function save(){let a=[];document.querySelectorAll('.row').forEach(r=>{let n=r.querySelector('.nm'),u=r.querySelector('.ul');if(n&&u&&n.value) a.push({name:n.value,url:u.value})});await fetch('/stations/save',{method:'POST',body:JSON.stringify(a)});alert('Saved!')}load()</script></body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

void handleStationsJson() {
  String json = "[";
  for (int i = 0; i < stationCount; i++) {
    if (i > 0) json += ",";
    json += "{\"name\":\"" + stations[i].name + "\",\"url\":\"" + stations[i].url + "\"}";
  }
  json += "]";
  server.send(200, "application/json", json);
}

void handleStationsSave() {
  if (server.method() == HTTP_POST) {
    String body = server.arg("plain");
    ArduinoJson::JsonDocument doc;
    ArduinoJson::DeserializationError err = ArduinoJson::deserializeJson(doc, body);
    if (err) { server.send(400, "text/plain", "Bad JSON"); return; }
    stationCount = 0;
    for (ArduinoJson::JsonObject st : doc.as<ArduinoJson::JsonArray>()) {
      if (stationCount < MAX_STATIONS) {
        stations[stationCount].name = st["name"].as<String>();
        stations[stationCount].url = st["url"].as<String>();
        stationCount++;
      }
    }
    saveStations();
    server.send(200, "text/plain", "OK");
  } else { server.send(405, "text/plain", "Method Not Allowed"); }
}

void handleWifi() {
  String html = "<!DOCTYPE html><html><head><meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>WiFi</title><style>body{background:#1a0f07;color:#e0c070;font-family:Georgia,serif;padding:20px;max-width:400px;margin:auto}h1{color:#e8c878;text-align:center;border-bottom:1px solid #5a3a1a;padding-bottom:8px}select,input{width:100%;padding:10px;margin:6px 0;background:#1c1208;color:#e0c070;border:1px solid #4a3a1a;border-radius:4px;font-size:13px}button{width:100%;padding:10px;background:linear-gradient(180deg,#d4a850,#8a6020);color:#1a0e04;border:none;border-radius:8px;cursor:pointer;font-weight:bold;margin:6px 0}.info{background:#1c1208;padding:10px;border-radius:4px;margin:8px 0;font-size:12px;border:1px solid #4a3a1a}a{color:#8a6a30;display:block;text-align:center;margin-top:12px}</style></head><body><h1>✦ WiFi</h1><form action='/wifi/connect' method='post'>";
  int n = WiFi.scanNetworks();
  html += "<select name='ssid'><option value=''>-- Select --</option>";
  for (int i = 0; i < n; i++) {
    html += "<option value='" + WiFi.SSID(i) + "'>" + WiFi.SSID(i) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
  }
  html += "</select><input type='password' name='pass' placeholder='Password'><button type='submit'>Connect</button></form>";
  html += "<div class='info'>Current: " + (WiFi.SSID().length() ? WiFi.SSID() : "none") + "<br>IP: " + (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "—") + "</div>";
  html += "<a href='/'>« Back</a></body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

void handleWifiConnect() {
  String ssid = server.arg("ssid");
  String pass = server.arg("pass");
  if (ssid.length() > 0) {
    prefs.begin("radio", false);
    prefs.putString("wifiSsid", ssid);
    prefs.putString("wifiPass", pass);
    prefs.end();
    server.send(200, "text/html", "<!DOCTYPE html><html><body><h2>Connecting to " + ssid + "...</h2><p>Device will reconnect. <a href='/'>Back</a></p></body></html>");
    delay(100);
    WiFi.begin(ssid.c_str(), pass.c_str());
  } else { server.sendHeader("Location", "/wifi"); server.send(302, "text/plain", ""); }
}

void handleReboot() { server.send(200, "text/plain", "Rebooting..."); delay(100); ESP.restart(); }

void webServerTask(void *param) {
  server.on("/", handleRoot);
  server.on("/play", handlePlay);
  server.on("/vol", handleVolume);
  server.on("/eq", handleEq);
  server.on("/api/status", handleStatus);
  server.on("/stations", handleStations);
  server.on("/stations.json", handleStationsJson);
  server.on("/stations/save", HTTP_POST, handleStationsSave);
  server.on("/wifi", handleWifi);
  server.on("/wifi/connect", handleWifiConnect);
  server.on("/reboot", handleReboot);
  server.begin();
  Serial.println("Web server started");
  while (true) { server.handleClient(); delay(5); }
}

void connectWiFi() {
  prefs.begin("radio", false);
  String ssid = prefs.getString("wifiSsid", "");
  String pass = prefs.getString("wifiPass", "");
  prefs.end();

  if (ssid.length() > 0) {
    Serial.printf("Connecting to WiFi: %s\n", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 30) {
      delay(500);
      Serial.print(".");
      attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("\nConnected! IP: %s\n", WiFi.localIP().toString().c_str());
      return;
    }
    Serial.println("\nFailed to connect");
  }

  Serial.println("Starting AP mode");
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("AP started: %s (IP: %s)\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("\n=== Spotpear ESP32-S3 Radio ===");

  displayInit();
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(COL_TEXT, TFT_BLACK);
  tft.drawString("Starting...", 120, 120, 2);

  loadEQ();
  applyEQ();
  loadStations();

  audio.setPinout(I2S_BCLK, I2S_LRCK, I2S_DOUT);
  audio.setVolumeSteps(MAX_VOL + 1);
  audio.setVolume(currentVolume);
  Audio::audio_info_callback = audio_callback;

  connectWiFi();

  xTaskCreatePinnedToCore(webServerTask, "web", 8192, NULL, 1, &webTaskHandle, 0);

  if (WiFi.status() == WL_CONNECTED) {
    requestStationSwitch(currentStation);
  }

  lcdNeedsRedraw = true;
}

void loop() {
  audio.loop();
  processPendingStationChange();

  if (pendingUnmute && millis() - pendingUnmuteAt > 2000) {
    int total = audio.inBufferFilled() + audio.inBufferFree();
    int pct1000 = total > 0 ? (int)((uint64_t)audio.inBufferFilled() * 1000 / total) : 0;
    if (pct1000 >= 1000) {
      pendingUnmute = false;
      audio.setMute(false);
    }
  }

  if (isFadingIn && millis() - channelSwitchStart > 8000) {
    isFadingIn = false;
  }

  displayUpdate();

  static unsigned long lastSerial = 0;
  if (millis() - lastSerial > 5000 && isPlaying) {
    Serial.printf("Status: '%s' | Track: '%s' | Vol: %d | Buff: %d/%d | RSSI: %d\n",
      stations[currentStation].name.c_str(), currentTrack.c_str(), currentVolume,
      audio.inBufferFilled(), audio.inBufferFree(), WiFi.RSSI());
    lastSerial = millis();
  }

  delay(5);
}
