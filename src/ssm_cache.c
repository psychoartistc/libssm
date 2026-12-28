#include <ssm_cache.h>
#include <ssm_freelist.h>
#include <ssm_object.h>
#include <ssm_types.h>

int ssm_cache_init(struct ssm_cache *cache, const char *name, ssm_u64 obj_size,
                   ssm_u64 slab_size, ssm_cache_allocate_slab_t on_allocate) {
  if (ssm_unlikely(!cache ||
                   (obj_size + sizeof(struct ssm_object)) > slab_size ||
                   !on_allocate || slab_size == 0 || obj_size == 0))
    return -SSM_EINVAL;

  cache->empty = SSM_NULL;
  cache->empty_count = 0;

  cache->full = SSM_NULL;
  cache->full_count = 0;

  cache->partial = SSM_NULL;
  cache->partial_count = 0;

  cache->name = name;

  cache->object_size = obj_size;
  cache->slab_size = slab_size;

  cache->on_allocate = on_allocate;

  return 0;
}

void *ssm_cache_allocate(struct ssm_cache *cache) {
  struct ssm_slab_metadata *slab;

  if (ssm_unlikely(!cache))
    goto fail;

  if (cache->partial_count != 0) {
    slab = cache->partial;
    cache->partial = slab->partial_next;
    // cache->partial_count--;
  } else if (cache->empty_count != 0) {
    slab = cache->empty;
    cache->empty = slab->empty_next;
    // cache->empty_count--;
  } else {
    slab = ssm_cache_new_slab(cache);

    /* no mem */
    if (!slab)
      goto fail;
  }

  struct ssm_object *obj = ssm_slab_allocate_obj(slab);
  if (!obj)
    goto fail;

  return (obj + sizeof(struct ssm_object));
fail:
  return SSM_NULL;
}

void ssm_cache_deallocate(void *ptr);

struct ssm_slab_metadata *ssm_cache_new_slab(struct ssm_cache *cache) {
  if (ssm_unlikely(!cache))
    goto fail;

  struct ssm_slab_metadata *slab = cache->on_allocate(cache);
  if (!slab)
    goto fail;

  void *slab_mem = (void *)(slab + sizeof(struct ssm_slab_metadata));
  for (ssm_u64 i = 0; i < ssm_cache_slab_fits(cache); i++) {

    void *ptr = slab_mem + (i * sizeof(struct ssm_object));
  }
fail:
  return SSM_NULL;
}
