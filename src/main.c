#include <ssm_cache.h>
#include <ssm_freelist.h>
#include <ssm_platform.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void *slab_alloc(struct ssm_cache *cache) {
  return malloc(cache->slab_size + sizeof(struct ssm_slab_metadata));
}

static void die(const char *f, ...) {
  va_list va;
  va_start(va, f);
  vfprintf(stderr, f, va);
  putchar('\n');
  va_end(va);
  exit(-1);
}

int main() {
  struct ssm_cache cache1, cache2, cache3;
  int r;

  r = ssm_cache_init(&cache1, "kmalloc-64", 64, 4096, slab_alloc);
  if (r < 0)
    die("kmalloc-64\n");
  r = ssm_cache_init(&cache2, "kmalloc-2048", 2048, 5012, slab_alloc);
  if (r < 0)
    die("kmalloc-2048\n");
  r = ssm_cache_init(&cache3, "kmalloc-4096", 4096, 8300, slab_alloc);
  if (r < 0)
    die("kmalloc-4096\n");

  return 0;
}
