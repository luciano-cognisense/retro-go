# xjit: shared Xtensa JIT core (emitter, blocks, executable memory).
# Used by the PocketGBA ESP32-S3 firmware.
idf_component_register(SRCS "xjit_block.c" "xjit_exec.c"
                       INCLUDE_DIRS "include"
                       PRIV_REQUIRES esp_mm heap)
