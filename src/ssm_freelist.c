#include "ssm_freelist.h"

bool ssm_freelist_push(SSM_ATOMIC(ssm_u64) * head, void *memory) {
  if (ssm_unlikely(!head || !memory))
    return false;

  struct ssm_freelist_node *n = memory;
  ssm_u64 old = SSM_ATOMIC_LOAD(head, SSM_ATOMIC_RELAXED);

  for (;;) {
    n->next = ssm_freelist_unpack_ptr(old);

    ssm_u64 desired = ssm_freelist_pack_ptr(n, ssm_freelist_get_tag(old) + 1);
    if (SSM_ATOMIC_CAS(head, &old, desired, SSM_ATOMIC_RELEASE,
                       SSM_ATOMIC_RELAXED))
      return true;
  }
}

void *ssm_freelist_pop(SSM_ATOMIC(ssm_u64) * head) {
  if (ssm_unlikely(!head))
    return SSM_NULL;

  ssm_u64 old = SSM_ATOMIC_LOAD(head, SSM_ATOMIC_ACQUIRE);

  for (;;) {
    struct ssm_freelist_node *n = ssm_freelist_unpack_ptr(old);
    if (!n)
      return SSM_NULL;

    ssm_u64 desired =
        ssm_freelist_pack_ptr(n->next, ssm_freelist_get_tag(old) + 1);
    if (SSM_ATOMIC_CAS(head, &old, desired, SSM_ATOMIC_ACQUIRE,
                       SSM_ATOMIC_RELAXED))
      return n;
  }
}
