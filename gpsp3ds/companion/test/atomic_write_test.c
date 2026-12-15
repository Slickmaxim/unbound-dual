// Atomic-write helper tests (gpsp3ds/source/write_atomic.c): a failed
// write must leave the previous file intact and no .tmp behind.
#include "../../source/write_atomic.h"
#include <assert.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <unistd.h>

static void write_plain(const char *path, const char *data)
{
   FILE *f = fopen(path, "wb");
   assert(f);
   assert(fwrite(data, 1, strlen(data), f) == strlen(data));
   assert(fclose(f) == 0);
}

static bool read_all(const char *path, char *buf, size_t n)
{
   FILE *f = fopen(path, "rb");
   size_t got;
   if (!f) return false;
   got = fread(buf, 1, n - 1, f);
   fclose(f);
   buf[got] = 0;
   return true;
}

static bool exists(const char *path) { return access(path, F_OK) == 0; }

int main(void)
{
   char dir[] = "/tmp/atomic-write-test-XXXXXX";
   char path[512], tmp[600], buf[8192];
   assert(mkdtemp(dir));
   snprintf(path, sizeof(path), "%s/save.srm", dir);
   snprintf(tmp, sizeof(tmp), "%s.tmp", path);

   // 1. brand-new file
   assert(write_file_atomic(path, "hello-save", 10));
   assert(read_all(path, buf, sizeof(buf)) && !strcmp(buf, "hello-save"));
   assert(!exists(tmp));

   // 2. replace existing file
   assert(write_file_atomic(path, "newer-save-content", 18));
   assert(read_all(path, buf, sizeof(buf)) && !strcmp(buf, "newer-save-content"));
   assert(!exists(tmp));

   // 3. failed write (file-size limit hit mid-write): old file intact
   signal(SIGXFSZ, SIG_IGN);
   struct rlimit orig, lim;
   assert(getrlimit(RLIMIT_FSIZE, &orig) == 0);
   lim = orig; lim.rlim_cur = 4096;
   assert(setrlimit(RLIMIT_FSIZE, &lim) == 0);
   static char big[128 * 1024];
   memset(big, 'A', sizeof(big));
   assert(!write_file_atomic(path, big, sizeof(big)));
   assert(setrlimit(RLIMIT_FSIZE, &orig) == 0);
   assert(read_all(path, buf, sizeof(buf)) && !strcmp(buf, "newer-save-content"));
   assert(!exists(tmp));

   // 4. streaming variant: success
   char path2[512], tmp2[600];
   snprintf(path2, sizeof(path2), "%s/gpsp3d.cfg", dir);
   snprintf(tmp2, sizeof(tmp2), "%s.tmp", path2);
   write_plain(path2, "old=1\n");
   char stmp[1024];
   FILE *f = atomic_tmp_open(path2, stmp, sizeof(stmp));
   assert(f && !strcmp(stmp, tmp2));
   fprintf(f, "new=%d\n", 42);
   assert(atomic_commit(f, path2, stmp));
   assert(read_all(path2, buf, sizeof(buf)) && !strcmp(buf, "new=42\n"));
   assert(!exists(tmp2));

   // 5. streaming variant: failure while writing keeps the old file
   lim = orig; lim.rlim_cur = 16;
   assert(setrlimit(RLIMIT_FSIZE, &lim) == 0);
   f = atomic_tmp_open(path2, stmp, sizeof(stmp));
   assert(f);
   for (int i = 0; i < 200; i++)
      fprintf(f, "padding-padding-%d\n", i);
   assert(!atomic_commit(f, path2, stmp));   /* still under the limit: flush fails */
   assert(setrlimit(RLIMIT_FSIZE, &orig) == 0);
   assert(read_all(path2, buf, sizeof(buf)) && !strcmp(buf, "new=42\n"));
   assert(!exists(tmp2));

   puts("Atomic write: create/replace, size-limit failure keeps old file, streaming variant PASS");
   return 0;
}
