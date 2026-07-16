# Spotpear ESP32-S3 Internet Radio

Vintage radio-styled internet radio for the **Spotpear ESP32-S3 1.28" AI V4** round LCD board (GC9A01 + MAX98357A).

## Features

- 60+ preset stations (NRK, P4/Bauer Norway, RTÉ Ireland, BBC)
- Web UI with vintage radio cabinet aesthetic
- 6-band spectrum analyzer (radial) on LCD + web canvas
- Bass / Mid / Treble tone control (-12 to +12 dB) persisted to NVS
- Volume 0–30 with +6 dB digital boost at max
- Station list editor in web UI (add/remove/reorder)
- WiFi manager (AP mode + STA with saved credentials)
- Fade-in on channel switch
- Auto-reload of default station list on firmware version bump

## Hardware

| Component | Pin |
|-----------|-----|
| MAX98357A DOUT | GPIO 7 |
| MAX98357A BCLK | GPIO 15 |
| MAX98357A LRCK | GPIO 16 |
| GC9A01 LCD | TFT_eSPI custom setup |

### Speaker

The board is typically sold with a small 4 Ω speaker designed for speech/voice reproduction only.
For a full music listening experience, replace it with a **proper 4 Ω music speaker** (3–5 W recommended).
A larger magnet and paper/fibre cone make a dramatic difference in bass response and overall clarity.

## Default Stations

### Norway — NRK
NRK mP3, NRK P3, NRK P1, NRK Jazz, NRK Klassisk, NRK Alltid Nyheter

### Norway — P4-gruppen / Bauer Media
P4 Lyden av Norge, P5 Hits, P6 Rock, P7 Klem, P9 Retro, P10 Country, P11 Bandit, NRJ Norge,
Radio Norge, Radio Rock, Radio Topp 40, Radio Vinyl, Kiss Norge, Kisstory

### Ireland — RTÉ
RTÉ Radio 1, RTÉ 2fm, RTÉ Lyric FM, RTÉ RnaG

### Ireland — Commercial
Today FM, Newstalk, Spin 1038, FM104, 98FM, iRadio, Beat 102-103, Cork's 96FM, Red FM,
Live 95, WLR FM, Radio Nova, LMFM, East Coast FM, South East Radio, Midlands 103,
Shannonside FM, Highland Radio, Ocean FM, Galway Bay FM, Classic Hits, Sunshine 106.8,
Radio Kerry, Clare FM, KCLR, Dublin's Q102

### United Kingdom — BBC
BBC Radio 1, BBC Radio 2, BBC Radio 3, BBC Radio 4, BBC Radio 4 Extra,
BBC Radio 5 Live, BBC Radio 6 Music, BBC Radio 1Xtra, BBC World Service

## Build & Flash

Using `arduino-cli`:

```bash
arduino-cli compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,UploadSpeed=921600,CDCOnBoot=cdc" .
arduino-cli upload --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,UploadSpeed=921600,CDCOnBoot=cdc" --port /dev/ttyACM0 --input-dir /tmp/arduino/sketches/XXXXXXXX .
```

### One-command build script

```bash
./build.sh
```

### Required Libraries

- `TFT_eSPI` — with custom `User_Setups/Setup303_Spotpear_GC9A01.h`
- `ESP32-audioI2S` (by schreibfaul1)
- `ArduinoJson`

## Library Patches

### 1. MAX98357A digital boost (`Audio.cpp`)

In `ESP32-audioI2S/src/Audio.cpp`, find:

```cpp
constexpr float MAX_DB = 0.0f;   // full level
```

Change to:

```cpp
constexpr float MAX_DB = 6.0f;   // full level (+6 dB boost)
```

This allows the volume slider to push up to +6 dB (at the cost of potential clipping).

### 2. PSRAM default (`psram_unique_ptr.hpp`)

If you experience audio buffer corruption or crashes, in `ESP32-audioI2S/src/psram_unique_ptr.hpp`, change the `usePSRAM` default parameter from `true` to `false` in the `alloc` and `calloc` methods to avoid allocating audio buffers on PSRAM when it isn't stable.

### 3. Spectrum getters (`Audio.h`)

The `FFT_BANDS` spectrum data is available internally but missing public getters. The patch in `patches/0003-add-spectrum-getters.patch` adds:

```cpp
const uint8_t* getSpectrum() const;
uint8_t getSpectrumBand(uint8_t band) const;
```

Manual application:

```bash
for p in patches/*.patch; do
  patch -d $HOME/Arduino/libraries/ESP32-audioI2S -p1 < "$p"
done
```

## WiFi

On first boot the device starts in **AP mode**:
- SSID: `spotpear-radio`
- Pass: `12345678`

Connect to the AP, open `http://192.168.4.1`, go to **WiFi**, select your network and enter the password. The device will reboot and connect.

Alternatively set credentials in the source (`AP_SSID` / `AP_PASS`).
