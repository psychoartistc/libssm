#include <ssm_cache.h>

void ssm_cache_init(struct ssm_cache *cache, const char *name, ssm_u64 obj_size,
                    ssm_u64 slab_size, ssm_cache_allocate_slab_t on_allocate) {
  if (ssm_unlikely(!cache))
    ;
}

void *ssm_cache_allocate(struct ssm_cache *cache);

void ssm_cache_deallocate(void *ptr);

struct ssm_slab_metadata *ssm_cache_new_slab(struct ssm_cache *cache);
