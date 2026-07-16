#!/usr/bin/env bash
set -euo pipefail

FQBN="esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,UploadSpeed=921600,CDCOnBoot=cdc"

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
LIB_DIR="$HOME/Arduino/libraries"
AUDIO_DIR="$LIB_DIR/ESP32-audioI2S"
TFT_DIR="$LIB_DIR/TFT_eSPI"

# ---------- library checks ----------
if [ ! -d "$AUDIO_DIR/src" ]; then
  echo "ERROR: ESP32-audioI2S not found at $AUDIO_DIR"
  echo "Install: git clone https://github.com/schreibfaul1/ESP32-audioI2S.git \"$AUDIO_DIR\""
  exit 1
fi

if [ ! -d "$TFT_DIR/src" ]; then
  echo "ERROR: TFT_eSPI not found at $TFT_DIR"
  echo "Install via Arduino Library Manager or: git clone https://github.com/Bodmer/TFT_eSPI.git \"$TFT_DIR\""
  exit 1
fi

# ---------- apply patches ----------
echo "==> Applying library patches ..."

# Patch 1: MAX_DB boost
if grep -q "constexpr float MAX_DB = 0.0f;" "$AUDIO_DIR/src/Audio.cpp" 2>/dev/null; then
  sed -i 's/constexpr float MAX_DB = 0.0f;   \/\/ full level/constexpr float MAX_DB = 6.0f;   \/\/ full level (+6 dB boost)/' "$AUDIO_DIR/src/Audio.cpp"
  echo "  [patched] MAX_DB 0 -> +6 dB in Audio.cpp"
else
  echo "  [skip]    MAX_DB already patched or not found"
fi

# Patch 2: PSRAM default false in calloc/alloc
for cls in "" "_2d" "_3d"; do
  file="$AUDIO_DIR/src/psram_unique_ptr.hpp"
  # patch calloc defaults
  sed -i 's/bool usePSRAM = true)/bool usePSRAM = false)/g' "$file"
done
echo "  [patched] usePSRAM defaults to false in psram_unique_ptr.hpp"

# ---------- TFT setup ----------
TFT_USER_SETUP="$TFT_DIR/User_Setups/Setup303_Spotpear_GC9A01.h"
if [ ! -f "$TFT_USER_SETUP" ]; then
  echo "==> Installing TFT setup file ..."
  cp "$SCRIPT_DIR/tft_setup/Setup303_Spotpear_GC9A01.h" "$TFT_USER_SETUP"
  echo "  Copied to $TFT_USER_SETUP"
else
  echo "==> TFT setup already present"
fi

# ensure TFT_eSPI knows about it
TFT_USER_SETUP_SELECT="$TFT_DIR/User_Setup_Select.h"
if [ -f "$TFT_USER_SETUP_SELECT" ]; then
  if ! grep -q "Setup303_Spotpear_GC9A01" "$TFT_USER_SETUP_SELECT" 2>/dev/null; then
    echo "WARNING: Setup303_Spotpear_GC9A01.h not referenced in User_Setup_Select.h"
    echo "  Manually set USER_SETUP=303 or symlink User_Setup.h -> User_Setups/Setup303_Spotpear_GC9A01.h"
  fi
fi

# ---------- compile ----------
echo "==> Compiling firmware ..."
arduino-cli compile --fqbn "$FQBN" "$SCRIPT_DIR"

echo ""
echo "Done. Binary at:"
ls -1 "$SCRIPT_DIR/build/"*.bin 2>/dev/null || echo "  (check arduino-cli cache output)"
