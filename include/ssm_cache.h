#ifndef SSM_CACHE_H_
#define SSM_CACHE_H_

#include <ssm_platform.h>
#include <ssm_slab.h>

struct ssm_cache {
  const char *name;

  SSM_ATOMIC(ssm_u64) * cache;

  struct ssm_slab_metadata *empty;
  struct ssm_slab_metadata *partial;
  struct ssm_slab_metadata *full;

  ssm_u64 empty_count;
  ssm_u64 partial_count;
  ssm_u64 full_count;

  ssm_u64 id;

  ssm_u64 object_size;
  ssm_u64 slab_size;
};

#endif
