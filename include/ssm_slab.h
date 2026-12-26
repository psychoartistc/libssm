#ifndef SSM_SLAB_H_
#define SSM_SLAB_H_

#include <ssm_platform.h>

#define SSM_SLAB_EMPTY 0
#define SSM_SLAB_PARTIAL 1
#define SSM_SLAB_FULL 2

#define SSM_SLAB_LINKS(s)                                                      \
  struct ssm_slab_metadata *s##_next;                                          \
  struct ssm_slab_metadata *s##_prev

struct ssm_slab_metadata {
  ssm_u64 cache_id;

  SSM_SLAB_LINKS(empty);
  SSM_SLAB_LINKS(partial);
  SSM_SLAB_LINKS(full);

  // 0=   empty
  // 1>=   partial
  ssm_u64 obj_refcount;

  // SSM_SLAB_***
  ssm_u8 state;
};

#endif
