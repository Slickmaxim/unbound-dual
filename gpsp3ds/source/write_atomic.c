#include "write_atomic.h"
#include <string.h>

/* Move tmp over path, replacing the target. Some FAT implementations
 * refuse to rename over an existing file, so fall back to remove+rename
 * (the window with no file at all is then just two directory ops). */
static bool replace_with_tmp(const char *tmp, const char *path)
{
   if (rename(tmp, path) == 0)
      return true;
   remove(path);
   if (rename(tmp, path) == 0)
      return true;
   remove(tmp);
   return false;
}

bool write_file_atomic(const char *path, const void *data, size_t size)
{
   char tmp[1024];
   FILE *f;
   if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp))
      return false;
   f = fopen(tmp, "wb");
   if (!f)
      return false;
   if (size && fwrite(data, 1, size, f) != size)
   {
      fclose(f);
      remove(tmp);
      return false;
   }
   if (fclose(f) != 0)
   {
      remove(tmp);
      return false;
   }
   return replace_with_tmp(tmp, path);
}

FILE *atomic_tmp_open(const char *path, char *tmp, size_t tmpsize)
{
   if (snprintf(tmp, tmpsize, "%s.tmp", path) >= (int)tmpsize)
      return NULL;
   return fopen(tmp, "w");
}

bool atomic_commit(FILE *f, const char *path, const char *tmp)
{
   bool ok = !ferror(f);
   if (fclose(f) != 0)
      ok = false;
   if (!ok)
   {
      remove(tmp);
      return false;
   }
   return replace_with_tmp(tmp, path);
}
