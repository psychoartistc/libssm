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
  struct ssm_cache cache;
  int r = ssm_cache_init(&cache, "kmalloc", 64, 4096, slab_alloc);
  if (r < 0)
    die("cache failure: %d", r);

  void *mem;
  r = ssm_cache_allocate(&cache, &mem);
  if (r < 0)
    die("allocate failure: %d", r);

  int *m = mem;
  *m = 4;

  r = ssm_cache_deallocate(mem);
  if (r < 0)
    die("deallocate failure: %d", r);

  r = ssm_cache_allocate(&cache, &mem);
  if (r < 0)
    die("allocate failure 2: %d", r);

  printf("%d", *(int *)mem);
  return 0;
}
