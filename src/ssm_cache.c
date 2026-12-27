#include <ssm_cache.h>
#include <ssm_object.h>
#include <ssm_types.h>

int ssm_cache_init(struct ssm_cache *cache, const char *name, ssm_u64 obj_size,
                   ssm_u64 slab_size, ssm_cache_allocate_slab_t on_allocate) {
  if (ssm_unlikely(!cache ||
                   (obj_size + sizeof(struct ssm_object)) > slab_size ||
                   !on_allocate || slab_size == 0 || obj_size == 0))
    goto inval;

inval:
  return SSM_EINVAL;
}

void *ssm_cache_allocate(struct ssm_cache *cache);

void ssm_cache_deallocate(void *ptr);

struct ssm_slab_metadata *ssm_cache_new_slab(struct ssm_cache *cache);
