#ifndef SSM_OBJECT_H_
#define SSM_OBJECT_H_

#include <ssm_cache.h>
#include <ssm_platform.h>

#define SSM_OBJECT_IN_USE 1
#define SSM_OBJECT_FREE 0

#define SSM_OBJECT_MAGIC 0xDEADC0DE

struct ssm_object {
  ssm_u64 magic;
  struct ssm_slab_metadata *slab;

  /* SSM_OBJECT_*** */
  ssm_u8 state;
};

int ssm_object_from_mem(void *ptr, struct ssm_object **obj);

static inline ssm_u64 ssm_cache_slab_fits(struct ssm_cache *cache) {
  return ssm_div_floor64(cache->slab_size,
                         cache->object_size + sizeof(struct ssm_object));
}

static inline ssm_u64 ssm_slab_free_objs(struct ssm_slab_metadata *slab) {
  return ssm_cache_slab_fits(slab->cache) -
         SSM_ATOMIC_LOAD(&slab->obj_refcount, SSM_ATOMIC_SEQ_CST);
}

#endif
