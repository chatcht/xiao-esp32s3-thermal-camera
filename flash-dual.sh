#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
board=esp32:esp32:XIAO_ESP32S3:CDCOnBoot=default,USBMode=hwcdc,PSRAM=opi
arduino-cli compile --fqbn "$board" Thermal
if [ -n "${1:-}" ]; then
  arduino-cli upload --port "$1" --fqbn "$board" Thermal
fi
