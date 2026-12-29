#ifndef SSM_UTILS_H_
#define SSM_UTILS_H_

#include <ssm_platform.h>

#define SSM_DOUBLY_LINKS(s, type)                                              \
  struct type *s##_next;                                                       \
  struct type *s##_prev

#define SSM_DOUBLY_LINKS_INIT(s, prefix)                                       \
  s->prefix##_next = NULL;                                                     \
  s->prefix##_prev = NULL

static inline ssm_u64 ssm_div_ceil64(ssm_u64 a, ssm_u64 b) {
  return (a + b - 1) / b;
}

static inline ssm_u64 ssm_div_floor64(ssm_u64 a, ssm_u64 b) { return a / b; }

#endif
