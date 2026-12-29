#ifndef SSM_CACHE_H_
#define SSM_CACHE_H_

#include <ssm_platform.h>
#include <ssm_slab.h>
#include <ssm_utils.h>

struct ssm_cache;

typedef void *(*ssm_cache_allocate_slab_t)(struct ssm_cache *cache);

struct ssm_cache {
  const char *name;

  struct ssm_slab_metadata *empty;
  struct ssm_slab_metadata *partial;
  struct ssm_slab_metadata *full;

  ssm_u64 empty_count;
  ssm_u64 partial_count;
  ssm_u64 full_count;

  ssm_u64 object_size;
  ssm_u64 slab_size;

  ssm_cache_allocate_slab_t on_allocate;

  SSM_SPINLOCK_TYPE spinlock;
};

struct ssm_object;

int ssm_cache_init(struct ssm_cache *cache, const char *name, ssm_u64 obj_size,
                   ssm_u64 slab_size, ssm_cache_allocate_slab_t on_allocate);

int ssm_cache_allocate(struct ssm_cache *cache, void **out);

int ssm_cache_deallocate(void *ptr);

struct ssm_slab_metadata *ssm_cache_new_slab(struct ssm_cache *cache);

#endif
