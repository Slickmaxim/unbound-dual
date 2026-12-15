
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <3ds.h>
#include "3ds_utils.h"

typedef s32 (*ctr_callback_type)(void);
static bool has_rosalina;

static LightLock ctr_flush_lock = 1;

void flush_cache_locked(const void *p, u32 size)
{
   LightLock_Lock(&ctr_flush_lock);
   svcFlushProcessDataCache(CUR_PROCESS_HANDLE, (u32)p, size);
   LightLock_Unlock(&ctr_flush_lock);
}

void check_rosalina() {
   int64_t version;
   uint32_t major;

   has_rosalina = false;

   if (!svcGetSystemInfo(&version, 0x10000, 0)) {
      major = GET_VERSION_MAJOR(version);
      /* Some Rosalina builds (the patched remote-control one on the test
       * console included) do not report a version >= 8 here, so detection
       * fell back to libctru's svcBackdoor for dynarec cache flushes.
       * That backdoor corrupts its stack when an interrupt lands inside
       * it (the game-entry crash: pc=0 return through svcBackdoor), while
       * Rosalina's svcCustomBackdoor (ctr_clear_cache, svc 0x80) is safe.
       * If the version query answered at all, probe the custom backdoor
       * once with a harmless cache clean and trust it if we return. */
      if (major >= 8) {
         has_rosalina = true;
      } else {
         ctr_clear_cache();
         has_rosalina = true;
      }
      {
         extern void prof_log_line(const char *line);
         char buf[96];
         snprintf(buf, sizeof(buf), "Luma version %08x (major %u), Rosalina backdoor %s",
                  (unsigned)version, (unsigned)major, has_rosalina ? "custom" : "libctru");
         prof_log_line(buf);
      }
   }
}

static void ctr_invalidate_ICache_kernel(void)
{
   __asm__ volatile(
      "cpsid aif\n\t"
      "mov r0, #0\n\t"
      "mcr p15, 0, r0, c7, c5, 0\n\t");
}

static void ctr_flush_DCache_kernel(void)
{
   __asm__ volatile(
      "cpsid aif\n\t"
      "mov r0, #0\n\t"
      "mcr p15, 0, r0, c7, c10, 0\n\t");

}

void ctr_invalidate_ICache(void)
{
   LightLock_Lock(&ctr_flush_lock);
   svcBackdoor((ctr_callback_type)ctr_invalidate_ICache_kernel);
   LightLock_Unlock(&ctr_flush_lock);
}

void ctr_flush_DCache(void)
{
   LightLock_Lock(&ctr_flush_lock);
   svcBackdoor((ctr_callback_type)ctr_flush_DCache_kernel);
   LightLock_Unlock(&ctr_flush_lock);
}


void ctr_flush_invalidate_cache(void)
{
   LightLock_Lock(&ctr_flush_lock);
   if (has_rosalina) {
      ctr_clear_cache();
   } else {
      svcBackdoor((ctr_callback_type)ctr_flush_DCache_kernel);
      svcBackdoor((ctr_callback_type)ctr_invalidate_ICache_kernel);
   }
   LightLock_Unlock(&ctr_flush_lock);
}
