#include <ssm_object.h>
#include <ssm_types.h>

int ssm_object_from_mem(void *ptr, struct ssm_object **obj) {
  if (ssm_unlikely((ssm_u64)ptr < sizeof(struct ssm_object)) || !obj) {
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

  if (ssm_unlikely(!mdata->slab))
    return -SSM_EINVAL;

  struct ssm_slab_metadata *slab = mdata->slab;
  if (slab->magic != SSM_SLAB_MAGIC)
    return -SSM_EINVAL;

  *obj = mdata;
  return 0;
}
