# Spotpear ESP32-S3 Internet Radio

Vintage radio-styled internet radio for the **Spotpear ESP32-S3 1.28" AI V4** round LCD board (GC9A01 + MAX98357A).

## Features

- 50+ preset stations (NRK, P4/Bauer Norway, RTÉ, Irish stations)
- Web UI with vintage radio cabinet aesthetic
- 7-band spectrum analyzer (radial) on LCD + web canvas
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

**Speaker**: 4 Ω, 3 W+

## Build & Flash

Using `arduino-cli`:

```bash
arduino-cli compile --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,UploadSpeed=921600,CDCOnBoot=cdc" .
arduino-cli upload --fqbn "esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,UploadSpeed=921600,CDCOnBoot=cdc" --port /dev/ttyACM0 --input-dir /tmp/arduino/sketches/XXXXXXXX --port /dev/ttyACM0 .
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
- SSID: `DC MESH`
- Pass: `Blackpant3r`

Connect to the AP, open `http://192.168.4.1`, go to **WiFi**, select your network and enter the password. The device will reboot and connect.

Alternatively set credentials in the source (`AP_SSID` / `AP_PASS`).
