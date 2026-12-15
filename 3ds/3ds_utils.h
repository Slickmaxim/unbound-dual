#ifndef _3DS_UTILS_H
#define _3DS_UTILS_H

void ctr_invalidate_ICache(void);
void ctr_flush_DCache(void);
void ctr_flush_invalidate_cache(void);
/* Serialized svcFlushProcessDataCache: concurrent kernel cache flushes from
 * several threads/cores (dynarec SMC flush on the emulation thread, the
 * core-2 renderer's staging flush, the present thread's command-list flush)
 * deadlock inside the kernel, each flush waiting for the other core's
 * acknowledgement. Every direct kernel flush goes through this lock. */
void flush_cache_locked(const void *p, u32 size);

extern __attribute((weak)) unsigned int __ctr_svchax;

void check_rosalina();
void ctr_clear_cache(void);

void wait_for_input();
#define DEBUG_HOLD() do{printf("%s@%s:%d.\n",__FUNCTION__, __FILE__, __LINE__);fflush(stdout);wait_for_input();}while(0)
#define DEBUG_VAR(X) printf( "%-20s: 0x%08X\n", #X, (u32)(X))
#define DEBUG_VAR64(X) printf( #X"\r\t\t\t\t : 0x%016llX\n", (u64)(X))

#endif // _3DS_UTILS_H
