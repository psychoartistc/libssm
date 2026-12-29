#include <ssm_cache.h>
#include <ssm_freelist.h>
#include <ssm_object.h>
#include <ssm_types.h>
#include <stdio.h>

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

  SSM_SPINLOCK_INIT(&cache->spinlock);

  return 0;
}

int ssm_cache_allocate(struct ssm_cache *cache, void **out) {
  struct ssm_slab_metadata *slab;

  if (ssm_unlikely(!cache))
    return -SSM_EINVAL;

  SSM_SPINLOCK_LOCK(&cache->spinlock);

  if (cache->partial_count != 0) {
    slab = cache->partial;
  } else if (cache->empty_count != 0) {
    slab = cache->empty;
  } else {
    slab = ssm_cache_new_slab(cache);

    /* no mem */
    if (!slab)
      return -SSM_ENOMEM;
  }

  struct ssm_object *obj = ssm_slab_allocate_obj(slab);
  if (!obj)
    return -SSM_EINVAL;

  SSM_SPINLOCK_UNLOCK(&cache->spinlock);

  *out = (void *)((ssm_u64)obj + sizeof(struct ssm_object));
  return 0;
}

int ssm_cache_deallocate(void *ptr) {
  if (ssm_unlikely((ssm_u64)ptr < sizeof(struct ssm_object))) {

    return -SSM_EINVAL;
  }

  struct ssm_object *mdata =
      (struct ssm_object *)((ssm_u64)ptr - sizeof(struct ssm_object));

  if (ssm_unlikely(!ptr || !mdata))
    return -SSM_EINVAL;

  if (mdata->magic != SSM_OBJECT_MAGIC)
    return -SSM_EINVAL;

  if (mdata->state == SSM_OBJECT_FREE)
    return -SSM_DOUBLE_FREE;

  mdata->state = SSM_OBJECT_FREE;

  if (ssm_unlikely(!mdata->slab))
    return -SSM_EINVAL;

  struct ssm_slab_metadata *slab = mdata->slab;
  if (slab->magic != SSM_SLAB_MAGIC)
    return -SSM_EINVAL;

  struct ssm_cache *cache = slab->cache;
  ssm_freelist_push(&slab->free_objs, mdata);

  ssm_u64 refcount =
      SSM_ATOMIC_FETCH_SUB(&slab->obj_refcount, 1, SSM_ATOMIC_ACQ_REL);

  SSM_SPINLOCK_LOCK(&cache->spinlock);
  /* transist to empty*/
  if (refcount == 0) {
    /* delete from other linked lists */
    /* edge case where one slab fits only one object */
    if (ssm_cache_slab_fits(slab->cache) == 1) {
      slab->cache->full_count--;

      SSM_SLAB_REMOVE_FROM_LLIST(slab, full);
    } else {
      /* case where a slab fits more than 1 object */
      slab->cache->partial_count--;
      SSM_SLAB_REMOVE_FROM_LLIST(slab, partial);
    }
    SSM_SLAB_ADD_TO_LLIST(cache, slab, empty);
    slab->cache->empty_count++;

    slab->state = SSM_SLAB_EMPTY;
  }
  /* transist to partial if we are full (our taken objects are all we can
     fit in this slab)*/
  else if (refcount == (ssm_cache_slab_fits(slab->cache) - 1)) {
    slab->cache->full_count--;
    SSM_SLAB_REMOVE_FROM_LLIST(slab, full);

    slab->cache->partial_count++;
    SSM_SLAB_ADD_TO_LLIST(cache, slab, partial);

    slab->state = SSM_SLAB_PARTIAL;
  }
  SSM_SPINLOCK_UNLOCK(&cache->spinlock);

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
  SSM_ATOMIC_INIT(&slab->obj_refcount, 0);
  slab->empty_next = 0;
  slab->state = SSM_SLAB_EMPTY;
  SSM_ATOMIC_INIT(&slab->free_objs, 0);

  SSM_DOUBLY_LINKS_INIT(slab, full);
  SSM_DOUBLY_LINKS_INIT(slab, empty);
  SSM_DOUBLY_LINKS_INIT(slab, partial);

  SSM_SLAB_ADD_TO_LLIST(cache, slab, empty);
  cache->empty_count++;

  void *slab_mem = (void *)((ssm_u64)slab + sizeof(struct ssm_slab_metadata));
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
