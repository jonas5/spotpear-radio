#!/usr/bin/env bash
set -euo pipefail

FQBN="esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,UploadSpeed=921600,CDCOnBoot=cdc"

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
LIB_DIR="$HOME/Arduino/libraries"
AUDIO_DIR="$LIB_DIR/ESP32-audioI2S"
TFT_DIR="$LIB_DIR/TFT_eSPI"
JSON_DIR="$LIB_DIR/ArduinoJson"

# ---------- ensure arduino-cli ----------
if ! command -v arduino-cli &>/dev/null; then
  echo "==> Installing arduino-cli ..."
  curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR=/usr/local/bin sh
fi

# ---------- ESP32 board package ----------
echo "==> Installing ESP32 board package (this may take a while) ..."
arduino-cli core update-index 2>&1 | tail -1
arduino-cli core install esp32:esp32 2>&1 | tail -5

# ---------- required libraries ----------
install_lib() {
  local name="$1" dir="$2" repo="$3"
  if [ -d "$dir/src" ]; then
    echo "  [skip]    $name already installed"
    return
  fi
  echo "  [install] $name ..."
  git clone --depth=1 "$repo" "$dir"
}

echo "==> Installing required libraries ..."
install_lib "TFT_eSPI"         "$TFT_DIR"  "https://github.com/Bodmer/TFT_eSPI.git"
install_lib "ESP32-audioI2S"   "$AUDIO_DIR" "https://github.com/schreibfaul1/ESP32-audioI2S.git"
install_lib "ArduinoJson"      "$JSON_DIR"  "https://github.com/bblanchon/ArduinoJson.git"

# ---------- apply library patches ----------
echo "==> Applying library patches ..."

# Patch 1: MAX_DB 0 → +6 dB
if grep -q "constexpr float MAX_DB = 0.0f;" "$AUDIO_DIR/src/Audio.cpp" 2>/dev/null; then
  sed -i 's/constexpr float MAX_DB = 0.0f;   \/\/ full level/constexpr float MAX_DB = 6.0f;   \/\/ full level (+6 dB boost)/' "$AUDIO_DIR/src/Audio.cpp"
  echo "  [patched] MAX_DB 0 → +6 dB in Audio.cpp"
else
  echo "  [skip]    MAX_DB already patched or not found"
fi

# Patch 2: usePSRAM defaults to false
sed -i 's/bool usePSRAM = true)/bool usePSRAM = false)/g' "$AUDIO_DIR/src/psram_unique_ptr.hpp"
echo "  [patched] usePSRAM defaults → false in psram_unique_ptr.hpp"

# ---------- install TFT setup file ----------
TFT_USER_SETUP="$TFT_DIR/User_Setups/Setup303_Spotpear_GC9A01.h"
if [ ! -f "$TFT_USER_SETUP" ]; then
  echo "==> Installing TFT setup file ..."
  cp "$SCRIPT_DIR/tft_setup/Setup303_Spotpear_GC9A01.h" "$TFT_USER_SETUP"
else
  echo "==> TFT setup already present"
fi

# Select this setup in User_Setup_Select.h by commenting out the default
TFT_SELECT="$TFT_DIR/User_Setup_Select.h"
if [ -f "$TFT_SELECT" ] && ! grep -q "Setup303_Spotpear_GC9A01" "$TFT_SELECT" 2>/dev/null; then
  echo "==> Updating User_Setup_Select.h ..."
  sed -i 's|^#include <User_Setup.h>|// #include <User_Setup.h> (disabled by spotpear-radio build script)|' "$TFT_SELECT" 2>/dev/null || true
  sed -i 's|^#include "User_Setup.h"|// #include "User_Setup.h" (disabled by spotpear-radio build script)|' "$TFT_SELECT" 2>/dev/null || true
  echo "#include \"User_Setups/Setup303_Spotpear_GC9A01.h\"" >> "$TFT_SELECT"
fi

# ---------- compile ----------
echo ""
echo "==> Compiling firmware ..."
arduino-cli compile --fqbn "$FQBN" "$SCRIPT_DIR"

echo ""
echo "Done. Binary in arduino-cli sketch cache."
