/* gameplaySP
 *
 * Copyright (C) 2023 David Guillen Fandos <david@davidgf.net>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include "common.h"
#include "render_async.h"

const u8 *state_mem_read_ptr;
u8 *state_mem_write_ptr;

/* Bounds are checked before following lengths or copying values. State files
 * may be damaged; parsing must never trust a string terminator or array count. */
typedef struct { const u8 *key, *value, *next; unsigned keylen; u8 type; } bson_element;
static bool document_end(const u8 *src, const u8 **end)
{
  if (!src) return false;
  u32 n = bson_read_u32(src);
  if (n < 5 || n > GBA_STATE_MEM_SIZE || src[n - 1] != 0) return false;
  *end = src + n;
  return true;
}
static bool read_element(const u8 *p, const u8 *end, bson_element *e)
{
  if (p >= end - 1 || !*p) return false;
  e->type = *p++;
  e->key = p;
  const u8 *nul = memchr(p, 0, end - 1 - p);
  if (!nul) return false;
  e->keylen = (unsigned)(nul - p);
  e->value = p = nul + 1;
  size_t left = end - 1 - p, n;
  switch (e->type) {
    case BSON_TYPE_INT32:
      n = 4; break;
    case BSON_TYPE_DOC: case BSON_TYPE_ARR:
      if (left < 4) return false;
      n = bson_read_u32(p);
      if (n < 5 || n > left || p[n - 1]) return false;
      break;
    case BSON_TYPE_BIN: case BSON_TYPE_STR:
      if (left < 4) return false;
      n = bson_read_u32(p);
      if (e->type == BSON_TYPE_BIN) {
        if (left < 5 || n > left - 5 || p[4] != 0) return false;
        n += 5;
      } else {
        if (!n || n > left - 4 || p[4 + n - 1]) return false;
        n += 4;
      }
      break;
    default: return false;
  }
  if (n > left) return false;
  e->next = p + n;
  return true;
}
static bool valid_document(const u8 *src, size_t available, unsigned depth)
{
  if (available < 5 || depth > 16) return false;
  u32 n = bson_read_u32(src);
  if (n > available) return false;
  const u8 *end;
  if (!document_end(src, &end)) return false;
  const u8 *p = src + 4;
  while (p < end - 1) {
    bson_element e;
    if (!read_element(p, end, &e)) return false;
    if ((e.type == BSON_TYPE_DOC || e.type == BSON_TYPE_ARR) &&
        !valid_document(e.value, e.next - e.value, depth + 1)) return false;
    p = e.next;
  }
  return p == end - 1;
}
static const u8 *find_typed(const u8 *src, const char *key, u8 type)
{
  const u8 *end;
  if (!key || !document_end(src, &end)) return NULL;
  size_t keylen = strlen(key);
  const u8 *p = src + 4;
  while (p < end - 1) {
    bson_element e;
    if (!read_element(p, end, &e)) return NULL;
    if (keylen == e.keylen && !memcmp(key, e.key, keylen)) return e.type == type ? e.value : NULL;
    p = e.next;
  }
  return NULL;
}
bool bson_contains_key(const u8 *src, const char *key, u8 type)
{
  return find_typed(src, key, type) != NULL;
}
/* Core callers use this lookup for nested documents only. */
const u8 *bson_find_key(const u8 *src, const char *key)
{
  return find_typed(src, key, BSON_TYPE_DOC);
}
bool bson_read_int32(const u8 *src, const char *key, u32 *value)
{
  const u8 *p = find_typed(src, key, BSON_TYPE_INT32);
  if (!p) return false;
  if (value) *value = bson_read_u32(p);
  return true;
}
bool bson_read_int32_array(const u8 *src, const char *key, u32 *value, unsigned count)
{
  const u8 *p = find_typed(src, key, BSON_TYPE_ARR);
  if (!p || count > (GBA_STATE_MEM_SIZE - 5) / 8 || bson_read_u32(p) != 5 + count * 8) return false;
  /* Validate every element before touching the destination. */
  const u8 *element = p + 4;
  for (unsigned i = 0; i < count; i++, element += 8)
    if (element[0] != BSON_TYPE_INT32 || element[1] != '0' + i / 10 ||
        element[2] != '0' + i % 10 || element[3]) return false;
  if (p[4 + count * 8]) return false;
  if (value) for (unsigned i = 0; i < count; i++) value[i] = bson_read_u32((&p[8 + i * 8]));
  return true;
}
bool bson_read_bytes(const u8 *src, const char *key, void *buffer, unsigned count)
{
  const u8 *p = find_typed(src, key, BSON_TYPE_BIN);
  if (!p || bson_read_u32(p) != count) return false;
  if (buffer) memcpy(buffer, p + 5, count);
  return true;
}

bool gba_load_state(const void* src)
{
  GBSP_RENDER_BARRIER();
  GBSP_RENDER_STATE_RESET();
  u32 i, tmp;
  u8* srcptr = (u8*)src;
  if (!src) return false;
  u32 docsize = bson_read_u32(srcptr);
  if (docsize != GBA_STATE_MEM_SIZE || !valid_document(srcptr, GBA_STATE_MEM_SIZE, 0))
    return false;

  if (!bson_read_int32(srcptr, "info-magic", &tmp) || tmp != GBA_STATE_MAGIC)
    return false;
  if (!bson_read_int32(srcptr, "info-version", &tmp) || tmp != GBA_STATE_VERSION)
    return false;

  // Validate that the state file makes sense before unconditionally reading it.
  if (!cpu_check_savestate(srcptr) ||
      !input_check_savestate(srcptr) ||
      !main_check_savestate(srcptr) ||
      !memory_check_savestate(srcptr) ||
      !sound_check_savestate(srcptr))
     return false;

  if (!(cpu_read_savestate(srcptr) &&
      input_read_savestate(srcptr) &&
      main_read_savestate(srcptr) &&
      memory_read_savestate(srcptr) &&
      sound_read_savestate(srcptr)))
  {
     // TODO: this should not happen if the validation above is accurate.
     return false;
  }

  // Generate converted palette (since it is not saved)
  for(i = 0; i < 512; i++)
  {
     palette_ram_converted[i] = convert_palette(eswap16(palette_ram[i]));
  }

  video_reload_counters();

  // Reset most of the frame state and dynarec state
#ifdef HAVE_DYNAREC
  if (dynarec_enable)
    flush_dynarec_caches();
#endif

  instruction_count = 0;
  reg[OAM_UPDATED] = 1;
#ifdef RETRO_GO
  {
    extern u8 gbsp_pal_dirty;   /* video.cpp: the renderer's palette copy */
    gbsp_pal_dirty = 1;
#if defined(XTENSA_ARCH) && defined(ESP_PLATFORM)
    extern void gbsp_vram_mark_all(void);   /* video.cpp: the renderer's VRAM copy */
    gbsp_vram_mark_all();
#endif
  }
#endif

  return true;
}

void gba_save_state(void* dst)
{
  GBSP_RENDER_BARRIER();
  u8 *stptr = (u8*)dst;
  u8 *wrptr = (u8*)dst;

  // Initial bson size
  bson_write_u32(wrptr, 0);

  // Add some info fields
  bson_write_int32(wrptr, "info-magic", GBA_STATE_MAGIC);
  bson_write_int32(wrptr, "info-version", GBA_STATE_VERSION);

  wrptr += cpu_write_savestate(wrptr);
  wrptr += input_write_savestate(wrptr);
  wrptr += main_write_savestate(wrptr);
  wrptr += memory_write_savestate(wrptr);
  wrptr += sound_write_savestate(wrptr);

  // The padding space is pushed into a padding field for easy parsing
  {
    const unsigned used = (unsigned)(wrptr - stptr);
    const unsigned overhead = 1 + 9 + 4 + 1 + 1;
    // Guard against the state outgrowing GBA_STATE_MEM_SIZE: the subtraction
    // below is unsigned, so it would wrap to a huge padsize and walk off the
    // end of the caller's buffer. Emitting a short document instead is safe --
    // gba_load_state() refuses it on the docsize check.
    if (used + overhead <= GBA_STATE_MEM_SIZE)
    {
      unsigned padsize = GBA_STATE_MEM_SIZE - used - overhead;
      *wrptr++ = 0x05;    // Byte array
      bson_write_cstring(wrptr, "zpadding");
      bson_write_u32(wrptr, padsize);
      *wrptr++ = 0;
      wrptr += padsize;
    }
  }

  *wrptr++ = 0;

  // Update the doc size  
  bson_write_u32(stptr, wrptr - stptr);
}


