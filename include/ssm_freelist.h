#ifndef SSM_FREELIST_H_
#define SSM_FREELIST_H_

/* lock free freelist (this is actually a stack but who cares)
 * with aba solution
 * https://en.wikipedia.org/wiki/Treiber_stack
 */

#include "ssm_platform.h"

#define SSM_FREELIST_PTR_MASK 0x0000FFFFFFFFFFFFULL
#define SSM_FREELIST_TAG_SHIFT 48

struct ssm_freelist_node {
  struct ssm_freelist_node *next;
};

bool ssm_freelist_push(SSM_ATOMIC(ssm_u64) * head, void *memory);
void *ssm_freelist_pop(SSM_ATOMIC(ssm_u64) * head);

static inline ssm_u64 ssm_freelist_pack_ptr(struct ssm_freelist_node *node,
                                            ssm_u16 tag) {
  return ((ssm_u64)node & SSM_FREELIST_PTR_MASK) |
         ((ssm_u64)tag << SSM_FREELIST_TAG_SHIFT);
}

static inline ssm_u16 ssm_freelist_get_tag(ssm_u64 val) {
  return (ssm_u16)(val >> SSM_FREELIST_TAG_SHIFT);
}

static inline struct ssm_freelist_node *ssm_freelist_unpack_ptr(ssm_u64 val) {
  ssm_u64 ptr = val & SSM_FREELIST_PTR_MASK;

  /* on amd64 canonical ptrs require
   * bits 48:63 to be copies of bit 47, that is 0s for userspace
   * and 1s for kernel space. If bit 47 is 1 we fill the
   * remaining 16 bits with 1 to avoid a #gp */
  /* doesnt do anything for other architectures */
  if (ptr & (1ULL << 47))
    ptr |= ~SSM_FREELIST_PTR_MASK;

  return (struct ssm_freelist_node *)ptr;
}

#endif
