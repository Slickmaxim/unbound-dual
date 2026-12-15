/* Savestate validation test: a valid state round-trips (serialize ->
 * run -> deserialize -> run reproduces the same frame), and corrupted
 * states (truncated content, lying lengths, out-of-range index fields,
 * unknown BSON types) are rejected without crashing the emulator.
 *
 * Usage: savestate_test <rom.gba> [save-file]
 * Exit code 0 iff every case behaves. Works on host (interpreter) and
 * under qemu-arm (dynarec) builds of the core.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "libretro.h"

static uint16_t frame[160][240];
static int failures;

static void vcb(const void *d, unsigned w, unsigned h, size_t pitch) {
   unsigned y; if (!d) return;
   for (y = 0; y < h; y++) memcpy(frame[y], (const char*)d + y * pitch, w * 2);
}
static size_t abatch(const int16_t *d, size_t n) { return n; }
static void asample(int16_t l, int16_t r) {}
static void ipoll(void) {}
static int16_t istate(unsigned p, unsigned d, unsigned i, unsigned id) { (void)p; (void)d; (void)i; (void)id; return 0; }
static bool env(unsigned cmd, void *data) {
   switch (cmd) {
   case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char**)data = "/tmp"; return true;
   case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: return true;
   case RETRO_ENVIRONMENT_GET_VARIABLE: {
     struct retro_variable *v = data;
     if (!strcmp(v->key, "gpsp_drc")) { v->value = "disabled"; return true; }
     return false; }
   default: return false; }
}

static uint32_t frame_hash(void) {
   const uint8_t *b = (const uint8_t*)frame;
   uint32_t h = 2166136261u;
   for (size_t k = 0; k < sizeof(frame); k++) h = (h ^ b[k]) * 16777619u;
   return h;
}

static void run_frames(int n) { for (int i = 0; i < n; i++) retro_run(); }

/* Locate a BSON element value by its cstring name: returns the value
 * pointer (just past name+NUL), or NULL. */
static unsigned char *find_value_after_name(unsigned char *buf, size_t size, const char *name)
{
   size_t nl = strlen(name);
   for (size_t i = 0; i + nl < size; i++)
      if (!memcmp(buf + i, name, nl) && buf[i + nl] == 0)
         return buf + i + nl + 1;
   return NULL;
}

static void put_u32le(unsigned char *p, uint32_t v)
{
   p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24;
}

static void expect_reject(const char *name, const unsigned char *data, size_t size)
{
   bool ok = retro_unserialize(data, size);
   run_frames(60);   /* emulator must still be alive and sane */
   printf("%-28s -> %s\n", name, ok ? "ACCEPTED (BAD)" : "rejected (ok)");
   if (ok) failures++;
}

int main(int argc, char **argv)
{
   struct retro_game_info gi = { argv[1], NULL, 0, NULL };
   FILE *f = fopen(argv[1], "rb");
   if (!f) return 1;
   fseek(f, 0, SEEK_END); gi.size = ftell(f); rewind(f);
   gi.data = malloc(gi.size);
   if (fread((void*)gi.data, 1, gi.size, f) != gi.size) return 1;
   fclose(f);

   retro_set_environment(env); retro_set_video_refresh(vcb); retro_set_audio_sample(asample);
   retro_set_audio_sample_batch(abatch); retro_set_input_poll(ipoll); retro_set_input_state(istate);
   retro_init();
   if (!retro_load_game(&gi)) { printf("load failed\n"); return 1; }

   if (argc > 2) {
      unsigned char *sram = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
      size_t ss = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
      f = fopen(argv[2], "rb");
      if (f && sram) { size_t got = fread(sram, 1, ss, f); printf("preloaded %zu save bytes\n", got); }
      if (f) fclose(f);
   }

   size_t ssize = retro_serialize_size();
   unsigned char *state = malloc(ssize), *work = malloc(ssize);

   run_frames(1500);
   if (!retro_serialize(state, ssize)) { printf("serialize failed\n"); return 1; }

   run_frames(600);
   uint32_t h1 = frame_hash();

   if (!retro_unserialize(state, ssize)) { printf("valid state rejected (BAD)\n"); return 1; }
   run_frames(600);
   uint32_t h2 = frame_hash();
   printf("roundtrip frame hash %08X vs %08X -> %s\n", h1, h2, h1 == h2 ? "ok" : "MISMATCH (BAD)");
   if (h1 != h2) failures++;

   /* sanity: the unmodified copy still loads */
   memcpy(work, state, ssize);
   if (!retro_unserialize(work, ssize)) { printf("valid copy rejected (BAD)\n"); failures++; }

   /* 1. half the buffer zeroed */
   memcpy(work, state, ssize);
   memset(work + ssize / 2, 0, ssize / 2);
   expect_reject("zeroed second half", work, ssize);

   /* 2. lying top-level doclen */
   memcpy(work, state, ssize);
   put_u32le(work, 0x7FFFFFFFu);
   expect_reject("huge doclen", work, ssize);

   /* 3. flash-bank-num out of range */
   memcpy(work, state, ssize);
   { unsigned char *v = find_value_after_name(work, ssize, "flash-bank-num");
     if (v) put_u32le(v, 99); }
   expect_reject("flash-bank-num=99", work, ssize);

   /* 4. DMA channel 2 src-dir out of range (3rd occurrence) */
   memcpy(work, state, ssize);
   { int seen = 0; unsigned char *p = work;
     while ((p = find_value_after_name(p, work + ssize - p, "src-dir")) != NULL) {
        if (++seen == 3) { put_u32le(p, 99); break; }
        p += 4;
     } }
   expect_reject("dma2 src-dir=99", work, ssize);

   /* 5. BIN length lying past the document (iwram) */
   memcpy(work, state, ssize);
   { unsigned char *v = find_value_after_name(work, ssize, "iwram");
     if (v) put_u32le(v, 0x00FFFFFFu); }
   expect_reject("iwram len huge", work, ssize);

   /* 6. timer prescale out of range */
   memcpy(work, state, ssize);
   { unsigned char *v = find_value_after_name(work, ssize, "prescale");
     if (v) put_u32le(v, 99); }
   expect_reject("timer prescale=99", work, ssize);

   /* 7. unknown BSON element type on info-magic */
   memcpy(work, state, ssize);
   { unsigned char *v = find_value_after_name(work, ssize, "info-magic");
     if (v) v[-strlen("info-magic") - 2] = 0x42; }
   expect_reject("info-magic type 0x42", work, ssize);

   printf(failures ? "FAIL (%d)\n" : "all savestate cases pass\n", failures);
   return failures ? 1 : 0;
}
