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

const u8 *state_mem_read_ptr;
u8 *state_mem_write_ptr;

/* Hard end of the top-level state buffer while loading (set by
 * gba_load_state). Every walk is clamped to it: claimed document and
 * element lengths come from the file and must never be trusted to stay
 * inside the 416 KiB buffer. NULL outside a load (doclen-only bounds). */
static const u8 *state_doc_limit;

static bool bson_validate_doc(const u8 *src, const u8 *doc_end, int depth);

/* Walk one document's elements, validating each fits inside doc_end.
 * Returns the value pointer (just past type+name) for key if present and
 * (want_type == 0 or the element type matches), else NULL. Any malformed
 * element before the key also fails the walk: writers only emit
 * INT32/BIN/DOC/ARR/STR elements, anything else is corruption. */
static const u8 *bson_find_typed(const u8 *src, const char *key, u8 want_type)
{
  unsigned keyl = strlen(key) + 1;
  u32 doclen;
  const u8 *doc_end, *p;

  if (!src)
    return NULL;
  if (state_doc_limit && src + 4 > state_doc_limit)
    return NULL;
  doclen = bson_read_u32(src);
  if (doclen < 5)
    return NULL;
  if (state_doc_limit && doclen > (u32)(state_doc_limit - src))
    return NULL;
  doc_end = src + doclen;
  p = src + 4;

  while (p < doc_end - 1)
  {
    u8 tp = *p++;
    const u8 *name_end = memchr(p, 0, (size_t)(doc_end - p));
    size_t nlen, elen;
    const u8 *val;
    if (!name_end)
      return NULL;
    nlen = (size_t)(name_end - p) + 1;
    val = name_end + 1;

    switch (tp)
    {
      case BSON_TYPE_INT32:
        elen = 4;
        break;
      case BSON_TYPE_BIN:
        if ((size_t)(doc_end - val) < 5)
          return NULL;
        elen = 5 + (size_t)bson_read_u32(val);
        break;
      case BSON_TYPE_DOC:
      case BSON_TYPE_ARR:
      {
        u32 sublen;
        if ((size_t)(doc_end - val) < 4)
          return NULL;
        sublen = bson_read_u32(val);
        if (sublen < 5 || sublen > (u32)(doc_end - val))
          return NULL;
        elen = sublen;
        break;
      }
      case BSON_TYPE_STR:
      {
        u32 slen;
        if ((size_t)(doc_end - val) < 4)
          return NULL;
        slen = bson_read_u32(val);
        if (slen < 1)
          return NULL;
        elen = 4 + (size_t)slen;
        break;
      }
      default:
        return NULL;
    }
    if (elen > (size_t)(doc_end - val))
      return NULL;

    if (nlen == keyl && !memcmp(key, p, keyl) &&
        (!want_type || tp == want_type))
      return val;
    p = val + elen;
  }
  return NULL;
}

/* Full structural validation: every element fits its document and the
 * document ends with the 0x00 terminator. Recurses into sub-documents
 * and arrays (bounded depth; writers nest at most 3 deep). */
static bool bson_validate_doc(const u8 *src, const u8 *doc_end, int depth)
{
  const u8 *p;
  if (depth > 8 || doc_end - src < 5)
    return false;
  p = src + 4;
  while (p < doc_end - 1)
  {
    u8 tp = *p++;
    const u8 *name_end = memchr(p, 0, (size_t)(doc_end - p));
    size_t elen;
    const u8 *val;
    if (!name_end)
      return false;
    val = name_end + 1;
    switch (tp)
    {
      case BSON_TYPE_INT32:
        elen = 4;
        break;
      case BSON_TYPE_BIN:
        if ((size_t)(doc_end - val) < 5)
          return false;
        elen = 5 + (size_t)bson_read_u32(val);
        break;
      case BSON_TYPE_DOC:
      case BSON_TYPE_ARR:
      {
        u32 sublen;
        if ((size_t)(doc_end - val) < 4)
          return false;
        sublen = bson_read_u32(val);
        if (sublen < 5 || sublen > (u32)(doc_end - val))
          return false;
        if (!bson_validate_doc(val, val + sublen, depth + 1))
          return false;
        elen = sublen;
        break;
      }
      case BSON_TYPE_STR:
      {
        u32 slen;
        if ((size_t)(doc_end - val) < 4)
          return false;
        slen = bson_read_u32(val);
        if (slen < 1)
          return false;
        elen = 4 + (size_t)slen;
        break;
      }
      default:
        return false;
    }
    if (elen > (size_t)(doc_end - val))
      return false;
    p = val + elen;
  }
  return p == doc_end - 1 && *p == 0;
}

bool bson_contains_key(const u8 *srcp, const char *key, u8 keytype)
{
  return bson_find_typed(srcp, key, keytype) != NULL;
}

const u8* bson_find_key(const u8 *srcp, const char *key)
{
  return bson_find_typed(srcp, key, 0);
}

bool bson_read_int32(const u8 *srcp, const char *key, u32* value)
{
  const u8* p = bson_find_typed(srcp, key, BSON_TYPE_INT32);
  if (!p)
    return false;
  *value = bson_read_u32(p);
  return true;
}

bool bson_check_bytes_size(const u8 *srcp, const char *key, unsigned cnt)
{
  const u8* p = bson_find_typed(srcp, key, BSON_TYPE_BIN);
  return p && bson_read_u32(p) == cnt;
}

bool bson_read_int32_array(const u8 *srcp, const char *key, u32* value, unsigned cnt)
{
  const u8* p = bson_find_typed(srcp, key, BSON_TYPE_ARR);
  const u8 *arr_end, *q;
  unsigned n = 0;
  if (!p)
    return false;
  /* p points at the array document: u32 total length, then elements
   * (u8 type, cstring name, u32 value), then a 0x00 terminator. Writers
   * emit exactly cnt INT32 elements; validate the whole array first so a
   * malformed one copies nothing. */
  arr_end = p + bson_read_u32(p);
  q = p + 4;
  while (q < arr_end - 1)
  {
    const u8 *name_end;
    if (*q != BSON_TYPE_INT32)
      return false;
    name_end = memchr(q + 1, 0, (size_t)(arr_end - (q + 1)));
    if (!name_end || (size_t)(arr_end - (name_end + 1)) < 4)
      return false;
    n++;
    q = name_end + 1 + 4;
  }
  if (q != arr_end - 1 || *q != 0 || n != cnt)
    return false;
  q = p + 4;
  while (n--)
  {
    const u8 *name_end = memchr(q + 1, 0, (size_t)(arr_end - (q + 1)));
    q = name_end + 1;
    *value++ = bson_read_u32(q);
    q += 4;
  }
  return true;
}

bool bson_read_bytes(const u8 *srcp, const char *key, void* buffer, unsigned cnt)
{
  const u8* p = bson_find_typed(srcp, key, BSON_TYPE_BIN);
  if (p) {
    unsigned bufsz = bson_read_u32(p);
    if (bufsz != cnt)
      return false;

    // Skip byte array type and size (the walk already proved this fits)
    memcpy(buffer, &p[5], cnt);
    return true;
  }
  return false;
}

static bool gba_load_state_inner(const void* src);

bool gba_load_state(const void* src)
{
  bool ok;
  /* Bound every walk to this buffer for the whole load: claimed lengths
   * in the file are never trusted beyond the 416 KiB state buffer. */
  state_doc_limit = (const u8*)src + GBA_STATE_MEM_SIZE;
  ok = bson_validate_doc((const u8*)src, state_doc_limit, 0) &&
       gba_load_state_inner(src);
  state_doc_limit = NULL;
  return ok;
}

static bool gba_load_state_inner(const void* src)
{
  u32 i, tmp;
  u8* srcptr = (u8*)src;
  u32 docsize = bson_read_u32(srcptr);
  if (docsize != GBA_STATE_MEM_SIZE)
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
  reg[REG_PAL_UPDATED] = 1;
  reg[REG_VRAM_UPDATED] = 0xFFFFFF;

  return true;
}

void gba_save_state(void* dst)
{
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
    unsigned used = wrptr - stptr;
    unsigned padsize;
    /* Writers above emit fixed-size fields totalling well under the cap;
     * guard anyway so a future field cannot underflow the padding size
     * and scribble past the state buffer. */
    if (used + 16 > GBA_STATE_MEM_SIZE)
    {
      stptr[GBA_STATE_MEM_SIZE - 1] = 0;
      bson_write_u32(stptr, GBA_STATE_MEM_SIZE);
      return;
    }
    padsize = GBA_STATE_MEM_SIZE - used;
    padsize -= 1 + 9 + 4 + 1 + 1;
    *wrptr++ = 0x05;    // Byte array
    bson_write_cstring(wrptr, "zpadding");
    bson_write_u32(wrptr, padsize);
    *wrptr++ = 0;
    wrptr += padsize;
  }

  *wrptr++ = 0;

  // Update the doc size  
  bson_write_u32(stptr, wrptr - stptr);
}


