#include "ssm_freelist.h"

bool ssm_freelist_push(_Atomic ssm_u64 *head, void *memory) {
  if (ssm_unlikely(!head || !memory))
    return false;

  struct ssm_freelist_node *n = memory;
  uint64_t old = SSM_ATOMIC_LOAD(head, SSM_ATOMIC_RELAXED);

  for (;;) {
    n->next = ssm_freelist_unpack_ptr(old);

    uint64_t desired = ssm_freelist_pack_ptr(n, ssm_freelist_get_tag(old) + 1);
    if (SSM_ATOMIC_CAS(head, &old, desired, SSM_ATOMIC_RELEASE,
                       SSM_ATOMIC_RELAXED))
      return true;
  }
}

void *ssm_freelist_pop(_Atomic ssm_u64 *head) {
  if (ssm_unlikely(!head))
    return NULL;

  uint64_t old = SSM_ATOMIC_LOAD(head, SSM_ATOMIC_ACQUIRE);

  for (;;) {
    struct ssm_freelist_node *n = ssm_freelist_unpack_ptr(old);
    if (!n)
      return NULL;

    uint64_t desired =
        ssm_freelist_pack_ptr(n->next, ssm_freelist_get_tag(old) + 1);
    if (SSM_ATOMIC_CAS(head, &old, desired, SSM_ATOMIC_ACQUIRE,
                       SSM_ATOMIC_RELAXED))
      return n;
  }
}
