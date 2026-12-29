#include <ssm_cache.h>
#include <ssm_object.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void *ssm_slab_allocate(struct ssm_cache *cache) {
  /* the slab allocator needs a backend to allocate it's slabs */
  /* in os architecture this is the VMA allocator or the page allocator */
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

static const ssm_u64 cache_sizes[7] = {32, 64, 128, 256, 512, 1028, 2048};
static struct ssm_cache caches[7];

static int size_to_cache_idx(ssm_u64 size) {
  /* binary search for the cache we need for a size */
  int left = 0;
  int right = 6;

  while (left <= right) {
    int mid = left + (right - left) / 2;

    if (size <= cache_sizes[mid]) {
      right = mid - 1;
    } else {
      left = mid + 1;
    }
  }

  /* -1 if no big of a cache is found */
  return left < 7 ? left : -1;
}

void *kmalloc(ssm_u64 size) {
  int idx = size_to_cache_idx(size);
  if (idx == -1)
    die("here you would fallback to another allocator, it would be malloc in "
        "this case");

  void *mem;
  int r = ssm_cache_allocate(&caches[idx], &mem);
  if (r < 0)
    return SSM_NULL;

  return mem;
}

void kfree(void *ptr) {
  int r;

  /* this function finds the cache by itself */
  r = ssm_cache_deallocate(ptr);
  if (r < 0)
    goto fail;

fail:
  die("attempted to free a bad pointer, error: %d", r);
}

int main() {
  int r;

  for (int i = 0; i < 7; i++) {
    r = ssm_cache_init(&caches[i], "kmalloc", cache_sizes[i], 4096,
                       ssm_slab_allocate);
    if (r < 0)
      die("failed to initialize cache %d (size %zu): %d", i, cache_sizes[i], r);
  }

  void *a = kmalloc(69);
  printf("allocated 69 bytes at 0x%p\n", a);

  void *b = kmalloc(128);
  printf("allocated 128 bytes at 0x%p\n", b);

  /* should crash! see die() in kmalloc() */
  kmalloc(5196);

  return 0;
}
