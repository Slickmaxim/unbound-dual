/* Atomic file replacement: write the full new content to "<path>.tmp"
 * next to the target, verify the write, then rename it over the target.
 * The previous file stays intact on any failure (full card, card removed,
 * power loss mid-write), unlike the old truncate-in-place pattern.
 * Plain stdio only, so the host test (companion/test/atomic_write_test.c)
 * compiles this file unchanged. */
#ifndef WRITE_ATOMIC_H
#define WRITE_ATOMIC_H

#include <stdio.h>
#include <stddef.h>
#include <stdbool.h>

/* Write data[0..size) to path atomically. Returns false (leaving any
 * existing file untouched) on open/write/close/rename failure. */
bool write_file_atomic(const char *path, const void *data, size_t size);

/* Streaming variant for writers that emit text through FILE*:
 * atomic_tmp_open() creates "<path>.tmp" and stores its path in tmp;
 * atomic_commit() checks the stream, closes it and renames over path. */
FILE *atomic_tmp_open(const char *path, char *tmp, size_t tmpsize);
bool atomic_commit(FILE *f, const char *path, const char *tmp);

#endif
