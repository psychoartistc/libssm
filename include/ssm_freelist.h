#ifndef SSM_FREELIST_H_
#define SSM_FREELIST_H_

#include "ssm_platform.h"

#define SSM_FREELIST_PTR_MASK 0x0000FFFFFFFFFFFFULL
#define SSM_FREELIST_TAG_SHIFT 48

struct ssm_freelist_node {
  struct ssm_freelist_node *next;
};

bool ssm_freelist_push(_Atomic ssm_u64 *head, void *memory);
void *ssm_freelist_pop(_Atomic ssm_u64 *head);

#endif
