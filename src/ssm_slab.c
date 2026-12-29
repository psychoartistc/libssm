#include <ssm_freelist.h>
#include <ssm_object.h>
#include <ssm_slab.h>
#include <stdio.h>

struct ssm_object *ssm_slab_allocate_obj(struct ssm_slab_metadata *slab) {
  if (ssm_unlikely(!slab || ssm_slab_free_objs(slab) == 0)) {
    goto fail;
  }

  struct ssm_cache *cache = slab->cache;

  void *mem = ssm_freelist_pop(&slab->free_objs);
  if (ssm_unlikely(!mem))
    goto fail;

  struct ssm_object *obj = mem;

  obj->state = SSM_OBJECT_IN_USE;
  obj->slab = slab;
  obj->magic = SSM_OBJECT_MAGIC;
  slab->obj_refcount++;

  if (slab->obj_refcount == 1) {
    SSM_SLAB_REMOVE_FROM_LLIST(slab, empty);
    slab->cache->empty_count--;

    /* if our slab fits only 1 object we once again */
    /* must go from empty immediately to full */
    if (ssm_cache_slab_fits(slab->cache) == 1) {
      printf("added to full\n");
      SSM_SLAB_ADD_TO_LLIST(cache, slab, full);
      slab->cache->full_count++;

    } else {
      /* otherwise go to partial */
      SSM_SLAB_ADD_TO_LLIST(cache, slab, partial);
      slab->cache->partial_count++;
    }
  } else if (slab->obj_refcount == ssm_cache_slab_fits(slab->cache)) {
    SSM_SLAB_REMOVE_FROM_LLIST(slab, partial);
    slab->cache->partial_count--;

    SSM_SLAB_ADD_TO_LLIST(cache, slab, full);
    slab->cache->full_count++;
  }
  return obj;
fail:
  return SSM_NULL;
}
