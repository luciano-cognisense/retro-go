set(R "")
file(GLOB R "${CMAKE_CURRENT_SOURCE_DIR}/../roms/*.gba")
idf_component_register(SRCS main.c INCLUDE_DIRS "." REQUIRES retro-go gbsp-libretro xjit esp_mm esp_partition vfs esp_rom EMBED_FILES ${R})
target_compile_options(${COMPONENT_LIB} PRIVATE -DRETRO_GO=1 -w)
