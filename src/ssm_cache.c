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

int ssm_cache_allocate(struct ssm_cache *cache, void **out) {
  struct ssm_slab_metadata *slab;

  if (ssm_unlikely(!cache))
    return -SSM_EINVAL;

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
      return -SSM_ENOMEM;
  }

  struct ssm_object *obj = ssm_slab_allocate_obj(slab);
  if (!obj)
    return -SSM_EINVAL;

  *out = (void *)((ssm_u64)obj + sizeof(struct ssm_object));
  return 0;
}

#define SSM_SLAB_REMOVE_FROM_LLIST(slab, type)                                 \
  do {                                                                         \
    if ((slab) == (slab)->cache->type)                                         \
      (slab)->cache->type = (slab)->type##_next;                               \
    if ((slab)->type##_next != SSM_NULL)                                       \
      (slab)->type##_next->type##_prev = (slab)->type##_prev;                  \
    if ((slab)->type##_prev != SSM_NULL)                                       \
      (slab)->type##_prev->type##_next = (slab)->type##_next;                  \
  } while (0)

#define SSM_SLAB_ADD_TO_LLIST(slab, type)                                      \
  do {                                                                         \
    (slab)->type##_next = (slab)->cache->type;                                 \
    (slab)->cache->type = (slab);                                              \
  } while (0)

int ssm_cache_deallocate(void *ptr) {
  if (ssm_unlikely((ssm_u64)ptr < sizeof(struct ssm_object))) {

    return -SSM_EINVAL;
  }

  struct ssm_object *mdata =
      (struct ssm_object *)((ssm_u64)ptr - sizeof(struct ssm_object));

  if (ssm_unlikely(!ptr || !mdata)) {
    return -SSM_EINVAL;
  }
  if (mdata->magic != SSM_OBJECT_MAGIC) {
    return -SSM_EINVAL;
  }

  if (mdata->state == SSM_OBJECT_FREE)
    return -SSM_DOUBLE_FREE;

  mdata->state = SSM_OBJECT_FREE;

  if (ssm_unlikely(!mdata->slab)) {
    return -SSM_EINVAL;
  }

  struct ssm_slab_metadata *slab = mdata->slab;
  if (slab->magic != SSM_SLAB_MAGIC) {
    return -SSM_EINVAL;
  }

  ssm_freelist_push(&slab->free_objs, mdata);

  /* transist to empty*/
  if (slab->obj_refcount == 1) {
    /* delete from other linked lists */
    SSM_SLAB_REMOVE_FROM_LLIST(slab, full);
    SSM_SLAB_REMOVE_FROM_LLIST(slab, partial);
    SSM_SLAB_ADD_TO_LLIST(slab, empty);

    slab->state = SSM_SLAB_EMPTY;
  }
  /* transist to partial if we are full (our taken objects are all we can
     fit)*/
  else if (slab->obj_refcount == ssm_cache_slab_fits(slab->cache)) {
    SSM_SLAB_REMOVE_FROM_LLIST(slab, full);
    SSM_SLAB_ADD_TO_LLIST(slab, partial);
    slab->state = SSM_SLAB_PARTIAL;
  }

  slab->obj_refcount--;

  return 0;
}

struct ssm_slab_metadata *ssm_cache_new_slab(struct ssm_cache *cache) {
  if (ssm_unlikely(!cache))
    goto fail;

  struct ssm_slab_metadata *slab = cache->on_allocate(cache);
  if (!slab)
    goto fail;

  slab->magic = SSM_SLAB_MAGIC;
  slab->cache = cache;
  slab->obj_refcount = 0;
  slab->empty_next = 0;
  slab->state = SSM_SLAB_EMPTY;
  SSM_ATOMIC_INIT(&slab->free_objs, 0);

  SSM_DOUBLY_LINKS_INIT(slab, full);
  SSM_DOUBLY_LINKS_INIT(slab, empty);
  SSM_DOUBLY_LINKS_INIT(slab, partial);

  SSM_SLAB_ADD_TO_LLIST(slab, empty);

  cache->empty_count++;

  void *slab_mem = (void *)(slab + sizeof(struct ssm_slab_metadata));
  ssm_u64 slot_size = sizeof(struct ssm_object) + cache->object_size;

  for (ssm_u64 i = 0; i < ssm_cache_slab_fits(cache); i++) {
    struct ssm_object *ptr = slab_mem + (i * slot_size);

    ptr->magic = SSM_OBJECT_MAGIC;
    ptr->slab = slab;
    ptr->state = SSM_OBJECT_FREE;
    ssm_freelist_push(&slab->free_objs, ptr);
  }

  return slab;

fail:
  return SSM_NULL;
}
