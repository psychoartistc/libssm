#include <ssm_freelist.h>
#include <ssm_object.h>
#include <ssm_slab.h>

struct ssm_object *ssm_slab_allocate_obj(struct ssm_slab_metadata *slab) {
  if (ssm_unlikely(!slab || ssm_slab_free_objs(slab) == 0)) {
    goto fail;
  }

  void *mem = ssm_freelist_pop(&slab->free_objs);
  if (ssm_unlikely(!mem)) {
    goto fail;
  }

  struct ssm_object *obj = mem;

  obj->state = SSM_OBJECT_IN_USE;
  obj->slab = slab;
  obj->magic = SSM_OBJECT_MAGIC;

  return obj;
fail:
  return SSM_NULL;
}
