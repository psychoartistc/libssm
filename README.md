# libssm - simple slab manager
ssm is a C slab allocator library primarily for bare metal targets  
the library bears no libc or os dependency  

## integrating to your project
change your environment includes and types in ssm_platform.h  
after that move all includes to a comfortable folder and add the source files to compilation  

## examples
### simple object popping
```c
#include <ssm_cache.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void *slab_alloc(struct ssm_cache *cache) {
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

int main() {
  struct ssm_cache cache;
  int r;

  /* 64 byte objects, 4096 byte slabs */
  /* that is around 64 objects in one slab */
  r = ssm_cache_init(&cache, "my_cache", 64, 4096, slab_alloc);
  if (r < 0)
    die("init error: %d\n", r);

  void *mem;
  r = ssm_cache_allocate(&cache, &mem);
  if (r < 0)
    die("allocate error: %d\n", r);

  /* do something with the memory */

  r = ssm_cache_deallocate(mem);
  if (r < 0)
    die("deallocate error: %d\n");

  return 0;
}
```

### kmalloc via multiple caches
```c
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
```


