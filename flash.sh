#!/usr/bin/env bash
set -euo pipefail

FQBN="esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,UploadSpeed=921600,CDCOnBoot=cdc"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SKETCH_CACHE=$(arduino-cli compile --fqbn "$FQBN" "$SCRIPT_DIR" 2>&1 | grep -oP '/tmp/arduino/sketches/[a-fA-F0-9]+' | head -1)

if [ -z "$SKETCH_CACHE" ]; then
  echo "ERROR: could not find build cache directory"
  exit 1
fi

PORT="${1:-/dev/ttyACM0}"
echo "==> Flashing to $PORT ..."
arduino-cli upload --fqbn "$FQBN" --port "$PORT" --input-dir "$SKETCH_CACHE" "$SCRIPT_DIR"
echo "Done."
