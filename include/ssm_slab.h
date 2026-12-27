#ifndef SSM_SLAB_H_
#define SSM_SLAB_H_

#include <ssm_platform.h>
#include <ssm_utils.h>

#define SSM_SLAB_EMPTY 0
#define SSM_SLAB_PARTIAL 1
#define SSM_SLAB_FULL 2

struct ssm_slab_metadata {
  struct ssm_cache *cache;

  SSM_DOUBLY_LINKS(empty, ssm_slab_metadata);
  SSM_DOUBLY_LINKS(partial, ssm_slab_metadata);
  SSM_DOUBLY_LINKS(full, ssm_slab_metadata);

  SSM_ATOMIC(ssm_u64) * free_objs;

  /* 0=   empty */
  /* 1>=   partial */
  ssm_u64 obj_refcount;

  // SSM_SLAB_***
  ssm_u8 state;
};

struct ssm_object *ssm_slab_allocate_objs(struct ssm_slab_metadata *slab,
                                          ssm_u64 n);

#endif
