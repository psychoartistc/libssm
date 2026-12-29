#ifndef SSM_SLAB_H_
#define SSM_SLAB_H_

#include <ssm_platform.h>
#include <ssm_utils.h>

#define SSM_SLAB_EMPTY 0
#define SSM_SLAB_PARTIAL 1
#define SSM_SLAB_FULL 2
#define SSM_SLAB_MAGIC 0x8BADF00D

#define SSM_SLAB_REMOVE_FROM_LLIST(slab, type)                                 \
  do {                                                                         \
    if ((slab) == (slab)->cache->type)                                         \
      (slab)->cache->type = (slab)->type##_next;                               \
    if ((slab)->type##_next != SSM_NULL)                                       \
      (slab)->type##_next->type##_prev = (slab)->type##_prev;                  \
    if ((slab)->type##_prev != SSM_NULL)                                       \
      (slab)->type##_prev->type##_next = (slab)->type##_next;                  \
  } while (0)

#define SSM_SLAB_ADD_TO_LLIST(slab_cache, slab, type)                          \
  do {                                                                         \
    (slab)->type##_next = (slab_cache)->type;                                  \
    (slab)->type##_prev = SSM_NULL;                                            \
    if ((slab_cache)->type != SSM_NULL) {                                      \
      (slab_cache)->type->type##_prev = (slab);                                \
    }                                                                          \
    (slab_cache)->type = (slab);                                               \
  } while (0)

struct ssm_slab_metadata {
  ssm_u64 magic;
  struct ssm_cache *cache;

  SSM_DOUBLY_LINKS(empty, ssm_slab_metadata);
  SSM_DOUBLY_LINKS(partial, ssm_slab_metadata);
  SSM_DOUBLY_LINKS(full, ssm_slab_metadata);

  SSM_ATOMIC(ssm_u64) free_objs;

  /* 0=   empty */
  /* 1>=   partial */
  SSM_ATOMIC(ssm_u64) obj_refcount;

  // SSM_SLAB_***
  ssm_u8 state;
};

struct ssm_object *ssm_slab_allocate_obj(struct ssm_slab_metadata *slab);

#endif
