#!/bin/bash
# Build the gbsp app with the experimental Xtensa dynarec profile.
# Same precondition as build-performance-v12.sh: exported ESP-IDF 5.3.1.
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$root"
die() { echo "build-dynarec-v1: $*" >&2; exit 1; }
cp gbsp/profiles/dynarec-v1.sdkconfig gbsp/sdkconfig
# without tools/patches/panic-hook the launcher has nothing to put in crash.log
grep -q esp_panic_putchar_hook "$IDF_PATH/components/esp_system/panic.c" || die "apply tools/patches/panic-hook to ESP-IDF"
./rg_tool.py build gbsp --target=esp32-s3-devkit --no-networking
h=gbsp/build/config/sdkconfig.h
for d in "CONFIG_ESP32S3_DATA_CACHE_64KB 1" "CONFIG_SPIRAM_SPEED 80" "CONFIG_GBSP_AUDIO_UNDERRUN_SILENCE 1" "CONFIG_RG_AUDIO_I2S_AUTO_CLEAR 1" "CONFIG_GBSP_ROM_BOUNCE_READ 1" "CONFIG_ESP_MAIN_TASK_STACK_SIZE 16384"; do
  grep -qxF "#define $d" $h || die "missing $d"
done
for n in CONFIG_ESP_SYSTEM_MEMPROT_FEATURE CONFIG_GBSP_RENDER_CORE1 CONFIG_GBSP_WAITSTATE_COMMON_BASE; do
  if grep -q "^#define $n 1" $h; then die "$n must be off"; fi
done
size=$(wc -c < gbsp/build/gbsp.bin | tr -d ' ')
[ "$size" -le $((0xd0000)) ] || die "gbsp.bin ($size bytes) exceeds the 0xd0000 partition"
echo "build-dynarec-v1: OK, gbsp/build/gbsp.bin $size bytes (partition 0xd0000)"
